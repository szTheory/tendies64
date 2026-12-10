/*
 * t64-supervisor: runs synthetic v1 or descriptor-backed real v2 under a
 * wall-clock backstop. Real reports are independently checked against raw
 * capture and process status before an atomic result is written.
 *
 * See docs/spec/result-protocol.md for the CLI and the result contract.
 */
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "t64_artifact_publisher.h"
#include "t64_classify.h"
#include "t64_input.h"
#include "t64_json.h"
#include "t64_jsonw.h"
#include "t64_num.h"
#include "t64_real_result.h"
#include "t64_real_fixture.h"
#include "t64_raw_capture.h"
#include "t64_replay.h"
#include "t64_save_flags.h"
#include "t64_sha256.h"
#include "t64_verified_input.h"
#include "t64_real_run_v1.h"
#include "tendies64/t64_facade.h"
#include "tendies64/t64_machine.h"
#ifdef T64_ENABLE_PHASE17_LOCAL
#include "t64_phase17_observe.h"
#include "t64_phase17_run_v1_pins.h"
#endif
#ifdef T64_PHASE17_TESTING
#include "t64_phase17_test_binding.h"
#endif

#ifndef T64_BUILD_ID
#define T64_BUILD_ID "0.0.0+synthetic"
#endif

#define FIXTURE_MAX_BYTES (64ull << 20)
#define LOG_LIMIT_MAX (64ull << 20)
#define REPORT_MAX_BYTES 512u
#define FSIZE_SLACK (64ull << 10)
/* K6: the child argument array is bounded by one checked push helper. The
 * slot sum below is every slot of the largest accepted option set (the raw
 * capture and the artifact pair are mutually exclusive, both are counted so
 * the sum stays an upper bound). A later plan that adds a flag extends the sum
 * in its own commit; the assertion then proves the array still fits. */
#define T64_SUP_CHILD_ARGS_CAPACITY 64u
#define T64_SUP_ARGS_RUNNER_PATH 1u
#define T64_SUP_ARGS_FIXTURE 2u
#define T64_SUP_ARGS_INPUT 2u
#define T64_SUP_ARGS_PROFILE 2u
#define T64_SUP_ARGS_RUN_V1 2u
#define T64_SUP_ARGS_TICKS 2u
#define T64_SUP_ARGS_ADVANCE_STEP 2u
#define T64_SUP_ARGS_VIDEO 2u
#define T64_SUP_ARGS_AUDIO 2u
#define T64_SUP_ARGS_RAW_CAPTURE 4u
#define T64_SUP_ARGS_ARTIFACT 4u
/* save flags 8: import descriptor 2, kind 2, format 2, export leaf 2 */
#define T64_SUP_ARGS_SAVE 8u
/* replay flags 8 (plan 09-07): record leaf 2 and checkpoint interval 2, or the
 * replay descriptor 2 and the report leaf 2 (the two groups are mutually
 * exclusive; both are counted so the sum stays an upper bound) */
#define T64_SUP_ARGS_REPLAY 8u
/* state export flags 4 (plan 09-08): the leaf 2 and the format 2 */
#define T64_SUP_ARGS_STATE 4u
/* state import flags 2 (plan 09-09): the forwarded descriptor option 2. No
 * legal run combines the save, replay, state export and state import families
 * (one artifact producer per run), but the sum counts every family as if all
 * co-occurred, so it stays an upper bound. */
#define T64_SUP_ARGS_STATE_IMPORT 2u
#define T64_SUP_CHILD_ARGS_SLOT_SUM                                          \
  (T64_SUP_ARGS_RUNNER_PATH + T64_SUP_ARGS_FIXTURE + T64_SUP_ARGS_INPUT +    \
   T64_SUP_ARGS_PROFILE + T64_SUP_ARGS_TICKS + T64_SUP_ARGS_ADVANCE_STEP +   \
   T64_SUP_ARGS_RUN_V1 +                                                     \
   T64_SUP_ARGS_VIDEO + T64_SUP_ARGS_AUDIO + T64_SUP_ARGS_RAW_CAPTURE +      \
   T64_SUP_ARGS_ARTIFACT + T64_SUP_ARGS_SAVE + T64_SUP_ARGS_REPLAY +         \
   T64_SUP_ARGS_STATE + T64_SUP_ARGS_STATE_IMPORT)
_Static_assert(T64_SUP_CHILD_ARGS_SLOT_SUM + 1u <= T64_SUP_CHILD_ARGS_CAPACITY,
               "the maximum child option set plus the terminating NULL must "
               "fit the child argument array");

typedef struct {
  char **slots;
  size_t count;
  size_t capacity;
} child_argv_list;

/* False when the next push plus the terminating NULL would not fit. */
static bool child_argv_push(child_argv_list *argv, char *value) {
  if (argv->count > SIZE_MAX - 2u || argv->count + 2u > argv->capacity) {
    return false;
  }
  argv->slots[argv->count++] = value;
  return true;
}

#define REAL_INPUT_SIZE 54u
#define REAL_INPUT_MAX_BYTES T64_VERIFIED_SCHEDULE_MAX_BYTES
#define REAL_GUEST_TICKS UINT64_C(530500)
#define REAL_INPUT_SHA256 \
  "6d5593bc2d95465b44ec7ce7785e5ff7d7d53605de9b039a021bc697d226186d"
#define REAL_ASSET_SHA256 \
  "f522db2e31a701f82597f399e76d55c9487760d015aff9d90176b463ae39a068"
#define REAL_PAYLOAD_SHA256 \
  "f716a90b1d36ec4253d096790791256d3543455e54473a755ff8c3d1199b15d5"
#define PROFILE_DESCRIPTOR                                                     \
  "{\"profile_id\":\"synthetic-stub\",\"schema\":\"t64.profile\","            \
  "\"schema_version\":1}\n"

/* ---- utilities --------------------------------------------------------- */

static volatile sig_atomic_t g_term = 0;

static void on_term(int sig) {
  (void)sig;
  g_term = 1;
}

static uint64_t now_ms(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u;
}

static int write_all(int fd, const void *p, size_t n) {
  const uint8_t *b = (const uint8_t *)p;
  while (n > 0) {
    ssize_t r = write(fd, b, n);
    if (r < 0 && errno == EINTR) {
      continue;
    }
    if (r <= 0) {
      return -1;
    }
    b += r;
    n -= (size_t)r;
  }
  return 0;
}

/*
 * Writes a temporary file next to PATH, then renames it over PATH. Returns 0
 * on success. The temporary name comes from mkstemp (PATH.tmp.XXXXXX,
 * created with O_EXCL), so two supervisors writing the same PATH never share
 * a temporary file, and nothing planted at a predictable name (a symlink, a
 * FIFO that would block open) is ever opened (IN-01).
 */
static int atomic_write(const char *path, const void *data, size_t len) {
  char tmp[4096];
  int fd;
  int n = snprintf(tmp, sizeof tmp, "%s.tmp.XXXXXX", path);
  if (n <= 0 || (size_t)n >= sizeof tmp) {
    return -1;
  }
  fd = mkstemp(tmp);
  if (fd < 0) {
    return -1;
  }
  if (fchmod(fd, 0644) != 0 || write_all(fd, data, len) != 0 || fsync(fd) != 0) {
    close(fd);
    unlink(tmp);
    return -1;
  }
  if (close(fd) != 0 || rename(tmp, path) != 0) {
    unlink(tmp);
    return -1;
  }
  return 0;
}

/* The destination checks of atomic_write without writing anything: the
 * temporary name must be creatable beside the path and the path must not be a
 * directory (a rename onto one fails). Nothing is left behind. Real mode proves
 * the outputs that follow an artifact publication before the guest runs, so a
 * later failure to write them cannot leave a published artifact next to a
 * failure record (plan 09-10, re-check R2 RC-01). */
static int atomic_write_probe(const char *path) {
  char tmp[4096];
  struct stat info;
  int fd;
  int n = snprintf(tmp, sizeof tmp, "%s.tmp.XXXXXX", path);
  if (n <= 0 || (size_t)n >= sizeof tmp) {
    return -1;
  }
  if (lstat(path, &info) == 0 && S_ISDIR(info.st_mode)) {
    return -1;
  }
  fd = mkstemp(tmp);
  if (fd < 0) {
    return -1;
  }
  close(fd);
  unlink(tmp);
  return 0;
}

static int is_hex64(const char *s) {
  size_t i;
  if (s == NULL || strlen(s) != 64) {
    return 0;
  }
  for (i = 0; i < 64; i++) {
    if (!((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'a' && s[i] <= 'f'))) {
      return 0;
    }
  }
  return 1;
}

static int valid_fixture_id(const char *s) {
  size_t i;
  size_t n = strlen(s);
  if (n == 0 || n > 64) {
    return 0;
  }
  for (i = 0; i < n; i++) {
    char c = s[i];
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
          (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-')) {
      return 0;
    }
  }
  return 1;
}

/* ---- result writers ----------------------------------------------------- */

#define J(x)                                                                   \
  do {                                                                         \
    if ((x) != T64_JSONW_OK) {                                                 \
      return -1;                                                               \
    }                                                                          \
  } while (0)

static int kv_str(t64_jsonw *w, const char *k, const char *v) {
  J(t64_jsonw_key(w, k, strlen(k)));
  J(t64_jsonw_string(w, v, strlen(v)));
  return 0;
}

static int kv_strn(t64_jsonw *w, const char *k, const char *v) {
  J(t64_jsonw_key(w, k, strlen(k)));
  if (v == NULL) {
    J(t64_jsonw_null(w));
  } else {
    J(t64_jsonw_string(w, v, strlen(v)));
  }
  return 0;
}

static int kv_int(t64_jsonw *w, const char *k, uint64_t v) {
  if (v > T64_MAX_SAFE_INT) {
    return -1;
  }
  J(t64_jsonw_key(w, k, strlen(k)));
  J(t64_jsonw_int(w, (int64_t)v));
  return 0;
}

static int build_result(char *buf, size_t cap, size_t *len, const t64_verdict *v,
                        const char *fixture_id, const char *fixture_digest,
                        const char *log_digest, const char *stop_reason,
                        uint64_t guest_tick, const char *profile_hash) {
  t64_jsonw w;
  char tick[24];
  snprintf(tick, sizeof tick, "%llu", (unsigned long long)guest_tick);
  t64_jsonw_init(&w, buf, cap);
  J(t64_jsonw_begin_object(&w));
  if (kv_str(&w, "build_id", T64_BUILD_ID) != 0) {
    return -1;
  }
  J(t64_jsonw_key(&w, "counts", 6));
  J(t64_jsonw_begin_object(&w));
  if (kv_int(&w, "fail_reported", v->counts.fail_reported) != 0 ||
      kv_int(&w, "log_bytes", v->counts.log_bytes) != 0 ||
      kv_int(&w, "log_bytes_total", v->counts.log_bytes_total) != 0 ||
      kv_int(&w, "log_lines", v->counts.log_lines) != 0 ||
      kv_int(&w, "pass_reported", v->counts.pass_reported) != 0 ||
      kv_int(&w, "unhandled_exception_lines",
             v->counts.unhandled_exception_lines) != 0) {
    return -1;
  }
  J(t64_jsonw_end_object(&w));
  if (kv_str(&w, "detail", t64_detail_name(v->detail)) != 0 ||
      kv_str(&w, "evidence_tier", "synthetic") != 0 ||
      kv_strn(&w, "fixture_digest", fixture_digest) != 0 ||
      kv_str(&w, "fixture_id", fixture_id) != 0 ||
      kv_str(&w, "guest_tick", tick) != 0 ||
      kv_strn(&w, "log_digest", log_digest) != 0 ||
      kv_str(&w, "outcome", t64_outcome_name(v->outcome)) != 0 ||
      kv_str(&w, "profile_hash", profile_hash) != 0 ||
      kv_str(&w, "profile_id", "synthetic-stub") != 0 ||
      kv_str(&w, "schema", "t64.result") != 0 ||
      kv_int(&w, "schema_version", 1) != 0) {
    return -1;
  }
  J(t64_jsonw_key(&w, "state_digest", 12));
  J(t64_jsonw_null(&w));
  if (kv_str(&w, "stop_reason", stop_reason) != 0) {
    return -1;
  }
  J(t64_jsonw_end_object(&w));
  J(t64_jsonw_finish(&w, len));
  return 0;
}

static int build_meta(char *buf, size_t cap, size_t *len, int wait_status,
                      uint64_t wall_ms) {
  t64_jsonw w;
  struct utsname un;
  const char *os = "unknown";
  if (uname(&un) == 0) {
    os = un.sysname;
  }
  t64_jsonw_init(&w, buf, cap);
  J(t64_jsonw_begin_object(&w));
  if (kv_str(&w, "core_identity", t64_core_identity()) != 0 ||
      kv_str(&w, "host_os", os) != 0) {
    return -1;
  }
  J(t64_jsonw_key(&w, "wait_status", 11));
  J(t64_jsonw_int(&w, (int64_t)wait_status));
  if (kv_int(&w, "wall_ms", wall_ms) != 0) {
    return -1;
  }
  J(t64_jsonw_end_object(&w));
  J(t64_jsonw_finish(&w, len));
  return 0;
}

/* ---- file helpers for the private work dir ----------------------------- */

static int create_private(const char *path) {
  int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
  return fd;
}

/*
 * Opens a file the runner may have replaced (WR-01). O_NONBLOCK keeps a
 * planted FIFO from blocking open() after the wall-clock backstop no longer
 * applies, O_NOFOLLOW refuses a symlink, and fstat must then show a regular
 * file. Returns the descriptor, -2 when the path does not exist, or -1 when
 * it exists but is unusable.
 */
static int open_runner_file(const char *path, struct stat *st) {
  int fd = open(path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
  if (fd < 0) {
    return errno == ENOENT ? -2 : -1;
  }
  if (fstat(fd, st) != 0 || !S_ISREG(st->st_mode)) {
    close(fd);
    return -1;
  }
  return fd;
}

/* Reads up to cap bytes of the runner's report. Returns the bytes read, 0
 * when the file is missing or empty, or -1 when the path is not a regular
 * file or a read failed. */
static long read_report(const char *path, uint8_t *buf, size_t cap) {
  struct stat st;
  size_t got = 0;
  int fd = open_runner_file(path, &st);
  if (fd == -2) {
    return 0;
  }
  if (fd < 0) {
    return -1;
  }
  while (got < cap) {
    ssize_t r = read(fd, buf + got, cap - got);
    if (r < 0 && errno == EINTR) {
      continue;
    }
    if (r < 0) {
      close(fd);
      return -1;
    }
    if (r == 0) {
      break;
    }
    got += (size_t)r;
  }
  close(fd);
  return (long)got;
}

/*
 * Reads the capture: the whole file, or log_limit+1 bytes when it is longer
 * (so an over-long capture is still seen as one). Returns 0 and fills *out
 * and *out_len (*out may be NULL for an empty file), or -1 when the capture
 * is missing, not a regular file, could not be allocated or was not read in
 * full (WR-02: never an empty or short capture that could pass).
 */
static int read_capture(const char *path, uint64_t log_limit, uint8_t **out,
                        size_t *out_len) {
  struct stat st;
  size_t want;
  size_t got = 0;
  uint8_t *buf;
  int fd = open_runner_file(path, &st);
  *out = NULL;
  *out_len = 0;
  if (fd < 0) {
    return -1;
  }
  if (st.st_size < 0) {
    close(fd);
    return -1;
  }
  want = (uint64_t)st.st_size > log_limit ? (size_t)log_limit + 1u
                                          : (size_t)st.st_size;
  buf = (uint8_t *)malloc(want + 1u);
  if (buf == NULL) {
    close(fd);
    return -1;
  }
  while (got < want) {
    ssize_t r = read(fd, buf + got, want - got);
    if (r < 0 && errno == EINTR) {
      continue;
    }
    if (r <= 0) {
      break;
    }
    got += (size_t)r;
  }
  close(fd);
  if (got != want) {
    free(buf);
    return -1;
  }
  *out = buf;
  *out_len = got;
  return 0;
}

static int read_real_capture(const char *path, uint8_t **out, size_t *out_len,
                             uint64_t *total_out) {
  struct stat st;
  size_t want;
  size_t got = 0u;
  uint8_t *buf;
  int fd = open_runner_file(path, &st);
  if (out == NULL || out_len == NULL || total_out == NULL) {
    if (fd >= 0) close(fd);
    return -1;
  }
  *out = NULL;
  *out_len = 0u;
  *total_out = 0u;
  if (fd < 0 || st.st_size < 0) {
    if (fd >= 0) close(fd);
    return -1;
  }
  want = st.st_size > 4096 ? 4096u : (size_t)st.st_size;
  buf = (uint8_t *)malloc(want + 1u);
  if (buf == NULL) {
    close(fd);
    return -1;
  }
  while (got < want) {
    ssize_t count = read(fd, buf + got, want - got);
    if (count < 0 && errno == EINTR) continue;
    if (count <= 0) break;
    got += (size_t)count;
  }
  close(fd);
  if (got != want) {
    free(buf);
    return -1;
  }
  *out = buf;
  *out_len = want;
  *total_out = (uint64_t)st.st_size;
  return 0;
}

/* ---- arguments ----------------------------------------------------------- */

typedef struct {
  const char *identity;
  const char *result;
  const char *meta;
  const char *work_dir;
  const char *fixture_id;
  const char *fixture;
  const char *fixture_sha;
  const char *profile;
  const char *input;
  const char *input_sha256;
  const char *capture_out;
  const char *raw_capture_dir;
  const char *artifact_dir;
  const char *save_import;
  const char *save_import_sha256;
  const char *save_kind;
  const char *save_format;
  const char *save_export_leaf;
  const char *replay_record;
  const char *replay_play;
  const char *replay_play_sha256;
  const char *replay_report;
  const char *state_export;
  const char *state_export_format;
  const char *state_import;
  const char *state_import_sha256;
  uint64_t state_import_size;
  uint64_t replay_checkpoint_interval;
  uint64_t replay_play_size;
  uint64_t input_size;
  uint64_t wall_ms;
  uint64_t bound;
  uint64_t log_limit;
  uint64_t raw_capture_max_bytes;
  uint64_t artifact_max_bytes;
  uint64_t save_import_size;
#ifdef T64_SUPERVISOR_TESTING
  uint64_t advance_step;
#endif
  uint64_t expect_pass;
  uint64_t video_observation_fd;
  uint64_t audio_observation_fd;
  int real_mode;
  int real_run_v1;
  int diagnostic;
  int seen_diagnostic;
  int long_form;
  int seen_long_form;
#ifdef T64_PHASE17_TESTING
  int real_run_v1_test;
#endif
  int input_options_seen;
  int raw_capture_dir_seen;
  int raw_capture_max_bytes_seen;
  int artifact_dir_seen;
  int artifact_max_bytes_seen;
  int save_import_seen;
  int save_import_size_seen;
  int save_import_sha256_seen;
  int save_kind_seen;
  int save_format_seen;
  int save_export_leaf_seen;
  int replay_record_seen;
  int replay_interval_seen;
  int replay_play_seen;
  int replay_play_size_seen;
  int replay_play_sha256_seen;
  int replay_report_seen;
  int state_export_seen;
  int state_export_format_seen;
  int state_import_seen;
  int state_import_size_seen;
  int state_import_sha256_seen;
#ifdef T64_SUPERVISOR_TESTING
  int advance_step_seen;
#endif
#ifdef T64_SUPERVISOR_TESTING
  uint64_t test_ready_fd;
  uint64_t test_gate_fd;
  const char *test_fault;
#endif
  char **runner_argv;
  int runner_argc;
} sup_args;

typedef struct {
  const char *name;
  const char **sp;
  uint64_t *np;
  int required;
  int seen;
} sup_opt;

/* Real-mode validation of the save flags (usage class). Returns false for any
 * violation. The runner repeats the grammar checks before the guest starts. */
static bool save_flags_valid(const sup_args *a) {
  uint32_t kind = 0u;
  uint32_t size = 0u;
  uint32_t format = 0u;
  const int import_any = a->save_import_seen || a->save_import_size_seen ||
                         a->save_import_sha256_seen;
  const int import_all = a->save_import_seen && a->save_import_size_seen &&
                         a->save_import_sha256_seen;

  if (!a->save_kind_seen && !a->save_format_seen && !import_any &&
      !a->save_export_leaf_seen) {
    return true;
  }
  if (!a->save_kind_seen || !a->save_format_seen ||
      !(import_any || a->save_export_leaf_seen) ||
      (import_any && !import_all) || a->raw_capture_dir_seen ||
      !t64_save_flags_kind(a->save_kind, &kind, &size) ||
      !t64_save_flags_format(a->save_format, &format)) {
    return false;
  }
  if (import_all &&
      (a->save_import == NULL || a->save_import[0] == '\0' ||
       a->save_import_size != (uint64_t)size ||
       !is_hex64(a->save_import_sha256))) {
    return false;
  }
  if (a->save_export_leaf_seen &&
      (a->save_export_leaf == NULL || a->save_export_leaf[0] == '\0' ||
       !a->artifact_dir_seen || a->artifact_max_bytes < (uint64_t)size ||
       !t64_save_flags_leaf_extension_ok(a->save_export_leaf))) {
    return false;
  }
  return true;
}

/* True when the leaf ends in the exact lowercase extension. */
static bool leaf_has_extension(const char *leaf, const char *extension) {
  const char *dot;
  if (leaf == NULL || leaf[0] == '\0') return false;
  dot = strrchr(leaf, '.');
  return dot != NULL && dot != leaf && strcmp(dot + 1, extension) == 0;
}

/* Real-mode validation of the replay flags (plan 09-07, usage class): record
 * needs the artifact pair and an interval that is a positive multiple of 16 not
 * above the bound; play needs the pair, the verified descriptor triple and a
 * report leaf; record and play exclude each other, raw capture and the save
 * flags. The runner repeats the checks before the guest starts. */
static bool replay_flags_valid(const sup_args *a) {
  const int group_play = a->replay_play_seen || a->replay_play_size_seen ||
                         a->replay_play_sha256_seen || a->replay_report_seen;
  const int group_record = a->replay_record_seen || a->replay_interval_seen;
  const int pair = a->artifact_dir_seen && a->artifact_max_bytes_seen;
  if (!group_play && !group_record) return true;
  if ((group_play && group_record) || a->raw_capture_dir_seen ||
      a->save_kind_seen || a->save_format_seen || a->save_import_seen ||
      a->save_export_leaf_seen || !pair) {
    return false;
  }
  if (group_record) {
    return a->replay_record_seen && a->replay_interval_seen &&
           leaf_has_extension(a->replay_record, "rpl") &&
           a->replay_checkpoint_interval >= T64_REPLAY_MIN_INTERVAL &&
           a->replay_checkpoint_interval % T64_REPLAY_MIN_INTERVAL == 0u &&
           a->replay_checkpoint_interval <= a->bound;
  }
  return a->replay_play_seen && a->replay_play_size_seen &&
         a->replay_play_sha256_seen && a->replay_report_seen &&
         a->replay_play != NULL && a->replay_play[0] != '\0' &&
         a->replay_play_size > 0u &&
         a->replay_play_size <= (uint64_t)T64_REPLAY_MAX_BYTES &&
         is_hex64(a->replay_play_sha256) &&
         leaf_has_extension(a->replay_report, "rpr");
}

/* Real-mode validation of the state export flags (plan 09-08, usage class):
 * the leaf and the exact format string come together, both need the artifact
 * pair, and one run has one artifact producer, so they are refused with raw
 * capture and with every save and replay flag. The leaf grammar and the
 * extension are the publisher's and the runner's (state-export-open); the
 * input triple is not an artifact producer and is allowed. The format string
 * is checked against the closed set {T64_STATE_CONTAINER_FORMAT,
 * T64_STATE_CONTAINER_FORMAT_V2, T64_STATE_CONTAINER_FORMAT_V3} only (plans
 * 10-15 and 13-10): this validator has the arguments and no profile, so it
 * cannot know which of the three a profile takes; the profile-aware pairing
 * (v1 with state 25, v2 with state 26, v3 with state 27) is the
 * runner's prelaunch check (runner/t64_real.c), a refusal at guest tick 0. */
static bool state_export_flags_valid(const sup_args *a) {
  const int any = a->state_export_seen || a->state_export_format_seen;
  const int pair = a->artifact_dir_seen && a->artifact_max_bytes_seen;
  if (!any) return true;
  if (!a->state_export_seen || !a->state_export_format_seen || !pair ||
      a->raw_capture_dir_seen) {
    return false;
  }
  if (a->save_import_seen || a->save_import_size_seen ||
      a->save_import_sha256_seen || a->save_kind_seen ||
      a->save_format_seen || a->save_export_leaf_seen ||
      a->replay_record_seen || a->replay_interval_seen ||
      a->replay_play_seen || a->replay_play_size_seen ||
      a->replay_play_sha256_seen || a->replay_report_seen) {
    return false;
  }
  return a->state_export != NULL && a->state_export[0] != '\0' &&
         strlen(a->state_export) <= 36u && a->state_export_format != NULL &&
         (strcmp(a->state_export_format, T64_STATE_CONTAINER_FORMAT) == 0 ||
          strcmp(a->state_export_format, T64_STATE_CONTAINER_FORMAT_V2) == 0 ||
          strcmp(a->state_export_format, T64_STATE_CONTAINER_FORMAT_V3) == 0);
}

/* Real-mode validation of the state import flags (plan 09-09, usage class):
 * the path, the exact size and the SHA-256 come together, the size is at most
 * the harness ceiling and the hash is 64 lowercase hex digits. One run has one
 * artifact producer, so the import is refused with raw capture, a custom input
 * schedule (the schedule options; the input path itself is mandatory in real
 * mode and takes its default), every save, replay and state export flag. This
 * is the same pair-rule block as the earlier families, decided before any
 * snapshot is prepared and before any child starts. The runner repeats the
 * family check for its forwarded options and refuses a profile outside the
 * composite family. */
static bool state_import_flags_valid(const sup_args *a) {
  const int any = a->state_import_seen || a->state_import_size_seen ||
                  a->state_import_sha256_seen;
  if (!any) return true;
  if (!a->state_import_seen || !a->state_import_size_seen ||
      !a->state_import_sha256_seen || a->raw_capture_dir_seen ||
      a->input_options_seen) {
    return false;
  }
  if (a->save_import_seen || a->save_import_size_seen ||
      a->save_import_sha256_seen || a->save_kind_seen || a->save_format_seen ||
      a->save_export_leaf_seen || a->replay_record_seen ||
      a->replay_interval_seen || a->replay_play_seen ||
      a->replay_play_size_seen || a->replay_play_sha256_seen ||
      a->replay_report_seen || a->state_export_seen ||
      a->state_export_format_seen) {
    return false;
  }
  return a->state_import != NULL && a->state_import[0] != '\0' &&
         a->state_import_size > 0u &&
         a->state_import_size <= (uint64_t)T64_VERIFIED_HARNESS_MAX_BYTES &&
         is_hex64(a->state_import_sha256);
}

static int parse_args(int argc, char **argv, sup_args *a) {
  sup_opt opts[] = {
      {"--identity", &a->identity, NULL, 1, 0},
      {"--result", &a->result, NULL, 1, 0},
      {"--meta", &a->meta, NULL, 1, 0},
      {"--work-dir", &a->work_dir, NULL, 1, 0},
      {"--wall-ms", NULL, &a->wall_ms, 1, 0},
      {"--bound", NULL, &a->bound, 1, 0},
      {"--log-limit", NULL, &a->log_limit, 1, 0},
      {"--fixture-id", &a->fixture_id, NULL, 1, 0},
      {"--fixture", &a->fixture, NULL, 1, 0},
      {"--fixture-sha256", &a->fixture_sha, NULL, 1, 0},
      {"--profile", &a->profile, NULL, 0, 0},
      {"--input", &a->input, NULL, 0, 0},
      {"--input-size", NULL, &a->input_size, 0, 0},
      {"--input-sha256", &a->input_sha256, NULL, 0, 0},
#ifdef T64_SUPERVISOR_TESTING
      {"--test-ready-fd", NULL, &a->test_ready_fd, 0, 0},
      {"--test-gate-fd", NULL, &a->test_gate_fd, 0, 0},
      {"--test-fault", &a->test_fault, NULL, 0, 0},
#endif
      {"--expect-pass", NULL, &a->expect_pass, 1, 0},
      {"--capture-out", &a->capture_out, NULL, 0, 0},
      {"--video-observation-fd", NULL, &a->video_observation_fd, 0, 0},
      {"--audio-observation-fd", NULL, &a->audio_observation_fd, 0, 0},
      {"--raw-capture-dir", &a->raw_capture_dir, NULL, 0, 0},
      {"--raw-capture-max-bytes", NULL, &a->raw_capture_max_bytes, 0, 0},
      {"--artifact-dir", &a->artifact_dir, NULL, 0, 0},
      {"--artifact-max-bytes", NULL, &a->artifact_max_bytes, 0, 0},
      {"--save-import", &a->save_import, NULL, 0, 0},
      {"--save-import-size", NULL, &a->save_import_size, 0, 0},
      {"--save-import-sha256", &a->save_import_sha256, NULL, 0, 0},
      {"--save-kind", &a->save_kind, NULL, 0, 0},
      {"--save-format", &a->save_format, NULL, 0, 0},
      {"--save-export-leaf", &a->save_export_leaf, NULL, 0, 0},
      {"--replay-record", &a->replay_record, NULL, 0, 0},
      {"--replay-checkpoint-interval", NULL, &a->replay_checkpoint_interval, 0,
       0},
      {"--replay-play", &a->replay_play, NULL, 0, 0},
      {"--replay-play-size", NULL, &a->replay_play_size, 0, 0},
      {"--replay-play-sha256", &a->replay_play_sha256, NULL, 0, 0},
      {"--replay-report", &a->replay_report, NULL, 0, 0},
      {"--state-export", &a->state_export, NULL, 0, 0},
      {"--state-export-format", &a->state_export_format, NULL, 0, 0},
      {"--state-import", &a->state_import, NULL, 0, 0},
      {"--state-import-size", NULL, &a->state_import_size, 0, 0},
      {"--state-import-sha256", &a->state_import_sha256, NULL, 0, 0},
#ifdef T64_SUPERVISOR_TESTING
      {"--advance-step", NULL, &a->advance_step, 0, 0},
#endif
  };
  size_t nopt = sizeof opts / sizeof opts[0];
  int i = 1;
  size_t k;
  int bad = 0;
  while (i < argc && strcmp(argv[i], "--") != 0) {
#ifdef T64_ENABLE_PHASE17_LOCAL
    if (strcmp(argv[i], "--real-run-v1") == 0) {
#ifdef T64_PHASE17_TESTING
      bad = 1;
      break;
#else
      if (a->real_mode || a->real_run_v1) {
        bad = 1;
        break;
      }
      a->real_mode = 1;
      a->real_run_v1 = 1;
      i++;
      continue;
#endif
    }
#endif
#ifdef T64_ENABLE_PHASE17_LOCAL
    if (strcmp(argv[i], "--diagnostic") == 0) {
      if (a->seen_diagnostic) {
        bad = 1;
        break;
      }
      a->seen_diagnostic = 1;
      a->diagnostic = 1;
      i++;
      continue;
    }
    if (strcmp(argv[i], "--qualifying-long-form") == 0) {
      if (a->seen_long_form) {
        bad = 1;
        break;
      }
      a->seen_long_form = 1;
      a->long_form = 1;
      i++;
      continue;
    }
#endif
#ifdef T64_PHASE17_TESTING
    if (strcmp(argv[i], "--real-run-v1-test") == 0) {
      if (a->real_mode || a->real_run_v1) {
        bad = 1;
        break;
      }
      a->real_mode = 1;
      a->real_run_v1 = 1;
      a->real_run_v1_test = 1;
      i++;
      continue;
    }
#endif
    if (strcmp(argv[i], "--real") == 0) {
      if (a->real_mode) {
        bad = 1;
        break;
      }
      a->real_mode = 1;
      i++;
      continue;
    }
    int found = 0;
    for (k = 0; k < nopt; k++) {
      if (strcmp(argv[i], opts[k].name) == 0) {
        found = 1;
        break;
      }
    }
    if (!found || i + 1 >= argc || opts[k].seen) {
      bad = 1;
      break;
    }
    if (strcmp(argv[i], "--input-size") == 0 ||
        strcmp(argv[i], "--input-sha256") == 0) {
      a->input_options_seen = 1;
    }
    if (strcmp(argv[i], "--raw-capture-dir") == 0) {
      a->raw_capture_dir_seen = 1;
    }
    if (strcmp(argv[i], "--raw-capture-max-bytes") == 0) {
      a->raw_capture_max_bytes_seen = 1;
    }
    if (strcmp(argv[i], "--artifact-dir") == 0) {
      a->artifact_dir_seen = 1;
    }
    if (strcmp(argv[i], "--artifact-max-bytes") == 0) {
      a->artifact_max_bytes_seen = 1;
    }
    if (strcmp(argv[i], "--save-import") == 0) {
      a->save_import_seen = 1;
    }
    if (strcmp(argv[i], "--save-import-size") == 0) {
      a->save_import_size_seen = 1;
    }
    if (strcmp(argv[i], "--save-import-sha256") == 0) {
      a->save_import_sha256_seen = 1;
    }
    if (strcmp(argv[i], "--save-kind") == 0) {
      a->save_kind_seen = 1;
    }
    if (strcmp(argv[i], "--save-format") == 0) {
      a->save_format_seen = 1;
    }
    if (strcmp(argv[i], "--save-export-leaf") == 0) {
      a->save_export_leaf_seen = 1;
    }
    if (strcmp(argv[i], "--replay-record") == 0) {
      a->replay_record_seen = 1;
    }
    if (strcmp(argv[i], "--replay-checkpoint-interval") == 0) {
      a->replay_interval_seen = 1;
    }
    if (strcmp(argv[i], "--replay-play") == 0) {
      a->replay_play_seen = 1;
    }
    if (strcmp(argv[i], "--replay-play-size") == 0) {
      a->replay_play_size_seen = 1;
    }
    if (strcmp(argv[i], "--replay-play-sha256") == 0) {
      a->replay_play_sha256_seen = 1;
    }
    if (strcmp(argv[i], "--replay-report") == 0) {
      a->replay_report_seen = 1;
    }
    if (strcmp(argv[i], "--state-export") == 0) {
      a->state_export_seen = 1;
    }
    if (strcmp(argv[i], "--state-export-format") == 0) {
      a->state_export_format_seen = 1;
    }
    if (strcmp(argv[i], "--state-import") == 0) {
      a->state_import_seen = 1;
    }
    if (strcmp(argv[i], "--state-import-size") == 0) {
      a->state_import_size_seen = 1;
    }
    if (strcmp(argv[i], "--state-import-sha256") == 0) {
      a->state_import_sha256_seen = 1;
    }
#ifdef T64_SUPERVISOR_TESTING
    if (strcmp(argv[i], "--advance-step") == 0) {
      a->advance_step_seen = 1;
    }
#endif
    opts[k].seen = 1;
    if (opts[k].sp != NULL) {
      *opts[k].sp = argv[i + 1];
    } else if (!t64_parse_u64(argv[i + 1], strlen(argv[i + 1]), opts[k].np)) {
      bad = 1;
    }
    i += 2;
  }
  if (!bad && i < argc && strcmp(argv[i], "--") == 0) {
    a->runner_argv = &argv[i + 1];
    a->runner_argc = argc - i - 1;
    if (a->runner_argc == 0) {
      bad = 1;
    }
  } else if (!bad && !a->real_mode) {
    bad = 1;
  } else if (!bad && i < argc) {
    bad = 1;
  }
  if (!bad && a->real_mode) {
    if (a->result == NULL || a->meta == NULL || a->work_dir == NULL ||
        a->wall_ms == 0u || a->fixture == NULL || a->input == NULL ||
        a->runner_argc != 0) {
      bad = 1;
    }
    if (!bad && a->video_observation_fd != 0u) {
      struct stat observation_stat;
      int observation_fd = (int)a->video_observation_fd;
      int observation_flags;
      if (a->video_observation_fd > (uint64_t)INT_MAX ||
          a->video_observation_fd <= (uint64_t)STDERR_FILENO ||
          fstat(observation_fd, &observation_stat) != 0 ||
          !S_ISFIFO(observation_stat.st_mode)) {
        bad = 1;
      } else {
        observation_flags = fcntl(observation_fd, F_GETFL);
        if (observation_flags < 0 ||
            (observation_flags & O_ACCMODE) != O_WRONLY) {
          bad = 1;
        }
      }
    }
    if (!bad && a->audio_observation_fd != 0u) {
      struct stat observation_stat;
      int observation_fd;
      int observation_flags;
      if (a->audio_observation_fd > (uint64_t)INT_MAX ||
          a->audio_observation_fd <= (uint64_t)STDERR_FILENO) {
        bad = 1;
      } else {
        observation_fd = (int)a->audio_observation_fd;
        if (fstat(observation_fd, &observation_stat) != 0 ||
            !S_ISFIFO(observation_stat.st_mode)) {
          bad = 1;
        } else {
          observation_flags = fcntl(observation_fd, F_GETFL);
          if (observation_flags < 0 ||
              (observation_flags & O_ACCMODE) != O_WRONLY) {
            bad = 1;
          }
        }
      }
    }
    if (!bad && a->input_options_seen) {
      if (a->input_size == 0u || a->input_size > REAL_INPUT_MAX_BYTES ||
          !is_hex64(a->input_sha256)) {
        bad = 1;
      }
    } else if (!bad) {
#ifdef T64_ENABLE_PHASE17_LOCAL
      if (a->real_run_v1) {
#ifdef T64_PHASE17_TESTING
        if (a->real_run_v1_test) {
          a->input_size = T64_PHASE17_TEST_INPUT_BYTES;
          a->input_sha256 = T64_PHASE17_TEST_INPUT_SHA256;
        } else
#endif
        {
        a->input_size = T64_PHASE17_RUN_INPUT_BYTES;
        a->input_sha256 = T64_PHASE17_RUN_INPUT_SHA256;
        }
      } else
#endif
      {
      a->input_size = REAL_INPUT_SIZE;
      a->input_sha256 = REAL_INPUT_SHA256;
      }
    }
    if (!bad && a->raw_capture_dir_seen) {
      if (a->raw_capture_dir == NULL || a->raw_capture_dir[0] == '\0' ||
          (a->raw_capture_max_bytes_seen &&
           (a->raw_capture_max_bytes == 0u ||
            a->raw_capture_max_bytes > T64_RAW_CAPTURE_MAX_BYTES))) {
        bad = 1;
      } else if (!a->raw_capture_max_bytes_seen) {
        a->raw_capture_max_bytes = T64_RAW_CAPTURE_DEFAULT_MAX_BYTES;
      }
    } else if (!bad && a->raw_capture_max_bytes_seen) {
      bad = 1;
    }
    /* The artifact pair is all or nothing, never defaulted, bounded, and
     * mutually exclusive with raw capture. */
    if (!bad && (a->artifact_dir_seen != a->artifact_max_bytes_seen)) {
      bad = 1;
    }
    if (!bad && a->artifact_dir_seen &&
        (a->artifact_dir == NULL || a->artifact_dir[0] == '\0' ||
         a->artifact_max_bytes == 0u ||
         a->artifact_max_bytes > T64_ARTIFACT_MAX_BYTES ||
         a->raw_capture_dir_seen)) {
      bad = 1;
    }
    /* Save import and export (plan 09-05): kind and format come together,
     * at least one of import or export leaf is present, the import trio is
     * all or none, tokens are closed lists, the import size is the exact kind
     * size, and an export leaf needs the artifact pair with a cap of at least
     * the kind size and an allowed extension. Never with raw capture. */
    if (!bad && !save_flags_valid(a)) {
      bad = 1;
    }
    if (!bad && a->bound == 0u) {
#ifdef T64_ENABLE_PHASE17_LOCAL
#ifdef T64_PHASE17_TESTING
      a->bound = a->real_run_v1_test ? T64_PHASE17_TEST_GUEST_BOUND
                                     : (a->real_run_v1
                                            ? T64_REAL_RUN_V1_GUEST_TICKS
                                            : REAL_GUEST_TICKS);
#else
      a->bound = a->real_run_v1 ? T64_REAL_RUN_V1_GUEST_TICKS
                                : REAL_GUEST_TICKS;
#endif
#else
      a->bound = REAL_GUEST_TICKS;
#endif
    } else if (!bad && a->bound > T64_REAL_GUEST_TICKS_CEILING) {
      bad = 1;
    }
    /* Replay record and play (plan 09-07): checked after the bound default. */
    if (!bad && !replay_flags_valid(a)) {
      bad = 1;
    }
    /* State export (plan 09-08): one artifact producer per run. */
    if (!bad && !state_export_flags_valid(a)) {
      bad = 1;
    }
    /* State import (plan 09-09): one artifact producer per run. */
    if (!bad && !state_import_flags_valid(a)) {
      bad = 1;
    }
    if (!bad && a->diagnostic && !a->real_run_v1) bad = 1;
    if (!bad && a->long_form && (!a->real_run_v1 || a->diagnostic)) bad = 1;
#ifdef T64_PHASE17_TESTING
    if (!bad && a->diagnostic && a->real_run_v1_test) bad = 1;
    if (!bad && a->long_form && a->real_run_v1_test) bad = 1;
#endif
#ifdef T64_ENABLE_PHASE17_LOCAL
    if (!bad && a->real_run_v1) {
      int bad_binding = 0;
#ifdef T64_PHASE17_TESTING
      if (a->real_run_v1_test) {
        bad_binding = a->profile == NULL ||
            strcmp(a->profile, T64_PHASE17_TEST_PROFILE_ID) != 0 ||
            a->bound != T64_PHASE17_TEST_GUEST_BOUND ||
            a->wall_ms != T64_REAL_RUN_V1_WALL_MS ||
            a->fixture_id == NULL ||
            strcmp(a->fixture_id, T64_PHASE17_TEST_FIXTURE_ID) != 0 ||
            a->fixture_sha == NULL ||
            strcmp(a->fixture_sha, T64_PHASE17_TEST_ROM_SHA256) != 0 ||
            a->input_size != T64_PHASE17_TEST_INPUT_BYTES ||
            a->input_sha256 == NULL ||
            strcmp(a->input_sha256, T64_PHASE17_TEST_INPUT_SHA256) != 0;
      } else
#endif
      {
        bad_binding = a->profile == NULL ||
            strcmp(a->profile, T64_PHASE17_RUN_PROFILE_ID) != 0 ||
            (a->long_form && a->bound != T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM) ||
            (!a->long_form && !a->diagnostic &&
             a->bound != T64_REAL_RUN_V1_GUEST_TICKS) ||
            (!a->long_form && a->diagnostic &&
             (a->bound <= T64_REAL_RUN_V1_GUEST_TICKS ||
              a->bound > T64_REAL_RUN_V1_GUEST_TICKS_LONG_CAP)) ||
            a->wall_ms != T64_REAL_RUN_V1_WALL_MS ||
            a->fixture_id == NULL ||
            strcmp(a->fixture_id, "phase16-libdragon-guest") != 0 ||
            a->fixture_sha == NULL ||
            strcmp(a->fixture_sha, T64_PHASE17_RUN_ROM_SHA256) != 0 ||
            a->input_size != T64_PHASE17_RUN_INPUT_BYTES ||
            a->input_sha256 == NULL ||
            strcmp(a->input_sha256, T64_PHASE17_RUN_INPUT_SHA256) != 0;
      }
      if (bad_binding || a->capture_out != NULL ||
          a->video_observation_fd != 0u || a->audio_observation_fd != 0u ||
          a->raw_capture_dir_seen || a->raw_capture_max_bytes_seen ||
          a->artifact_dir_seen || a->artifact_max_bytes_seen ||
          a->save_import_seen || a->save_import_size_seen ||
          a->save_import_sha256_seen || a->save_kind_seen ||
          a->save_format_seen || a->save_export_leaf_seen ||
          a->replay_record_seen || a->replay_interval_seen ||
          a->replay_play_seen || a->replay_play_size_seen ||
          a->replay_play_sha256_seen || a->replay_report_seen ||
          a->state_export_seen || a->state_export_format_seen ||
          a->state_import_seen || a->state_import_size_seen ||
          a->state_import_sha256_seen) {
        bad = 1;
      }
    }
    if (!bad && !a->real_run_v1 && a->profile != NULL) bad = 1;
#endif
#ifdef T64_SUPERVISOR_TESTING
    if (!bad && a->advance_step_seen &&
        (a->advance_step == 0u || a->advance_step > UINT64_C(32))) {
      bad = 1;
    }
#endif
#ifdef T64_SUPERVISOR_TESTING
    if ((a->test_ready_fd == 0u) != (a->test_gate_fd == 0u) ||
        a->test_ready_fd > (uint64_t)INT_MAX ||
        a->test_gate_fd > (uint64_t)INT_MAX ||
        (a->test_ready_fd != 0u && a->test_ready_fd <= STDERR_FILENO) ||
        (a->test_gate_fd != 0u && a->test_gate_fd <= STDERR_FILENO)) {
      bad = 1;
    }
    if (a->test_fault != NULL &&
        strcmp(a->test_fault, "argv-capacity-exhausted") != 0 &&
        strcmp(a->test_fault, "artifact-publish-probe") != 0 &&
        strcmp(a->test_fault, "artifact-write-limit-exact") != 0 &&
        strcmp(a->test_fault, "artifact-write-limit-over") != 0 &&
        strcmp(a->test_fault, "artifact-sync-preflight") != 0 &&
        strcmp(a->test_fault, "artifact-sync-after-rename") != 0 &&
        strcmp(a->test_fault, "capture-write-limit-exact") != 0 &&
        strcmp(a->test_fault, "capture-write-limit-over") != 0 &&
        strcmp(a->test_fault, "exit-nonzero") != 0 &&
        strcmp(a->test_fault, "capture-closed") != 0 &&
        strcmp(a->test_fault, "crash-after-output") != 0 &&
        strcmp(a->test_fault, "delay-after-output") != 0 &&
        strcmp(a->test_fault, "report-missing") != 0 &&
        strcmp(a->test_fault, "report-truncated") != 0 &&
        strcmp(a->test_fault, "report-oversize") != 0 &&
        strcmp(a->test_fault, "report-malformed") != 0 &&
        strcmp(a->test_fault, "report-unknown") != 0 &&
        strcmp(a->test_fault, "report-missing-log-sha256") != 0 &&
        strcmp(a->test_fault, "capture-short-eintr") != 0 &&
        strcmp(a->test_fault, "capture-retain-incomplete-stage") != 0 &&
        strcmp(a->test_fault, "capture-fail-write") != 0 &&
        strcmp(a->test_fault, "capture-fail-close") != 0 &&
        strcmp(a->test_fault, "capture-fail-fsync") != 0 &&
        strcmp(a->test_fault, "capture-fail-rename") != 0 &&
        strcmp(a->test_fault, "capture-missing-video") != 0 &&
        strcmp(a->test_fault, "capture-zero-video") != 0 &&
        strcmp(a->test_fault, "capture-truncate-video") != 0 &&
        strcmp(a->test_fault, "capture-precommit-barrier") != 0) {
      bad = 1;
    }
#endif
  } else if (!bad) {
    for (k = 0; k < nopt && !bad; k++) {
      if (opts[k].required && !opts[k].seen) bad = 1;
    }
    if (!bad &&
        (a->identity == NULL || strcmp(a->identity, "synthetic") != 0 ||
         a->wall_ms == 0u || a->log_limit > LOG_LIMIT_MAX ||
         a->fixture_id == NULL || !valid_fixture_id(a->fixture_id) ||
         a->fixture_sha == NULL || !is_hex64(a->fixture_sha) ||
         a->input != NULL || a->input_options_seen ||
         a->video_observation_fd != 0u || a->raw_capture_dir_seen ||
         a->raw_capture_max_bytes_seen || a->artifact_dir_seen ||
         a->artifact_max_bytes_seen || a->save_import_seen ||
         a->save_import_size_seen || a->save_import_sha256_seen ||
         a->save_kind_seen || a->save_format_seen || a->save_export_leaf_seen ||
         a->replay_record_seen || a->replay_interval_seen ||
         a->replay_play_seen || a->replay_play_size_seen ||
         a->replay_play_sha256_seen || a->replay_report_seen ||
         a->state_export_seen || a->state_export_format_seen ||
         a->state_import_seen || a->state_import_size_seen ||
         a->state_import_sha256_seen
#ifdef T64_SUPERVISOR_TESTING
         || a->advance_step_seen
#endif
         )) {
      bad = 1;
    }
  }
  return bad ? -1 : 0;
}

/* --result is needed to report anything, so find it even when parsing failed. */
static const char *find_opt_value(int argc, char **argv, const char *name) {
  int i;
  for (i = 1; i + 1 < argc; i++) {
    if (strcmp(argv[i], "--") == 0) {
      break;
    }
    if (strcmp(argv[i], name) == 0) {
      return argv[i + 1];
    }
  }
  return NULL;
}

/* ---- fixture ------------------------------------------------------------- */

static t64_fixture_state check_fixture(const char *path, const char *want_hex,
                               char digest_hex[T64_SHA256_HEX_SIZE],
                               int *have_digest) {
  struct stat st;
  t64_sha256_ctx ctx;
  uint8_t digest[T64_SHA256_DIGEST_SIZE];
  uint8_t chunk[65536];
  uint64_t total = 0;
  int fd;
  *have_digest = 0;
  if (lstat(path, &st) != 0) {
    return (errno == ENOENT || errno == ENOTDIR) ? T64_FIX_ABSENT : T64_FIX_BAD;
  }
  if (!S_ISREG(st.st_mode) || st.st_size < 0 ||
      (unsigned long long)st.st_size > FIXTURE_MAX_BYTES) {
    return T64_FIX_BAD;
  }
  fd = open(path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
  if (fd < 0) {
    return T64_FIX_BAD;
  }
  if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) {
    close(fd);
    return T64_FIX_BAD;
  }
  t64_sha256_init(&ctx);
  for (;;) {
    ssize_t r = read(fd, chunk, sizeof chunk);
    if (r < 0 && errno == EINTR) {
      continue;
    }
    if (r < 0) {
      close(fd);
      return T64_FIX_BAD;
    }
    if (r == 0) {
      break;
    }
    total += (uint64_t)r;
    if (total > FIXTURE_MAX_BYTES) {
      close(fd);
      return T64_FIX_BAD;
    }
    t64_sha256_update(&ctx, chunk, (size_t)r);
  }
  close(fd);
  t64_sha256_final(&ctx, digest);
  t64_sha256_hex(digest, digest_hex);
  *have_digest = 1;
  return strcmp(digest_hex, want_hex) == 0 ? T64_FIX_OK : T64_FIX_DIGEST_MISMATCH;
}

/* ---- main ---------------------------------------------------------------- */

typedef struct {
  char dir[4096];
  char report[4200];
  char capture[4200];
  char trace[4096];
  char out[4200];
  char err[4200];
  int made_dir;
} workset;

static void workset_cleanup(workset *ws) {
  const char *retain = getenv("T64_REAL_KEEP_WORKSET");
  if (!ws->made_dir) {
    return;
  }
  if (retain != NULL && strcmp(retain, "1") == 0) {
    ws->made_dir = 0;
    return;
  }
  unlink(ws->report);
  unlink(ws->capture);
  unlink(ws->trace);
  unlink(ws->out);
  unlink(ws->err);
  rmdir(ws->dir);
  ws->made_dir = 0;
}

static int real_resolve_sibling(const char *self_path, const char *name,
                                char *output, size_t capacity) {
  char resolved[4096];
  char *slash;
  int length;
  if (self_path == NULL || name == NULL || output == NULL || capacity == 0u ||
      realpath(self_path, resolved) == NULL) {
    return -1;
  }
  slash = strrchr(resolved, '/');
  if (slash == NULL) return -1;
  slash[1] = '\0';
  length = snprintf(output, capacity, "%s%s", resolved, name);
  return length > 0 && (size_t)length < capacity ? 0 : -1;
}

static int real_json_string_equals(const t64_json_node *container,
                                   const char *key, const char *expected) {
  const t64_json_node *value = t64_json_get(container, key);
  size_t length = strlen(expected);
  return value != NULL && value->type == T64_JSON_STRING &&
         value->len == length && memcmp(value->str, expected, length) == 0;
}

static int real_json_u64(const t64_json_node *container, const char *key,
                         uint64_t *value_out) {
  const t64_json_node *value = t64_json_get(container, key);
  return value != NULL && t64_json_u64_string(value, value_out);
}

static int real_json_copy_string(const t64_json_node *node, char *output,
                                 size_t capacity) {
  if (node == NULL || node->type != T64_JSON_STRING || output == NULL ||
      capacity == 0u || node->len >= capacity ||
      memchr(node->str, '\0', node->len) != NULL) {
    return 0;
  }
  memcpy(output, node->str, node->len);
  output[node->len] = '\0';
  return 1;
}

static int real_json_copy_identity(const t64_json_node *root, const char *key,
                                   char *output, size_t capacity,
                                   bool *present) {
  const t64_json_node *node = t64_json_get(root, key);
  if (node == NULL || output == NULL || present == NULL) return 0;
  if (node->type == T64_JSON_NULL) {
    output[0] = '\0';
    *present = false;
    return 1;
  }
  if (!real_json_copy_string(node, output, capacity)) return 0;
  *present = true;
  return 1;
}

static int real_checker_accepts(char *checker, char *report) {
  pid_t pid = fork();
  int status = 0;
  if (pid == 0) {
    char result_mode[] = "result";
    char *const args[] = {checker, result_mode, report, NULL};
    int null_fd = open("/dev/null", O_WRONLY);
    if (null_fd >= 0) {
      (void)dup2(null_fd, STDOUT_FILENO);
      (void)dup2(null_fd, STDERR_FILENO);
    }
    execv(checker, args);
    _exit(127);
  }
  if (pid < 0) return 0;
  while (waitpid(pid, &status, 0) < 0) {
    if (errno == EINTR) continue;
    return 0;
  }
  return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

#ifdef T64_ENABLE_PHASE17_LOCAL
static int real_phase17_expected_init(t64_real_run_v1_expected *expected,
                                      int diagnostic, int long_form,
                                      uint64_t bound) {
#ifdef T64_PHASE17_TESTING
  /* --diagnostic and --qualifying-long-form are refused in test mode, so the
   * authored binding is the only expected contract this target builds. */
  (void)diagnostic;
  (void)long_form;
  (void)bound;
  return t64_phase17_test_expected_init(expected) ? 1 : 0;
#else
  if (long_form) {
    return t64_phase18_expected_init_longform(expected) ? 1 : 0;
  }
  if (diagnostic && bound > 0u) {
    return t64_phase17_expected_init_diagnostic(expected, bound) ? 1 : 0;
  }
  (void)bound;
  return t64_phase17_expected_init(expected) ? 1 : 0;
#endif
}

static int real_phase17_input_path_matches(const char *path,
                                          uint64_t expected_size,
                                          const char *expected_sha256) {
  struct stat st;
  char digest[T64_SHA256_HEX_SIZE];
  int have_digest = 0;
  return path != NULL && expected_sha256 != NULL && lstat(path, &st) == 0 &&
         S_ISREG(st.st_mode) && st.st_size >= 0 &&
         (uint64_t)st.st_size == expected_size &&
         check_fixture(path, expected_sha256, digest, &have_digest) ==
             T64_FIX_OK &&
         have_digest != 0;
}

static int real_phase17_input_path_ok(const char *path) {
  return real_phase17_input_path_matches(path, T64_PHASE17_RUN_INPUT_BYTES,
                                         T64_PHASE17_RUN_INPUT_SHA256);
}
#endif

static int real_profile_identity(const t64_real_fixture *fixture,
                                 char profile_hex[T64_SHA256_HEX_SIZE],
                                 char asset_hex[T64_SHA256_HEX_SIZE],
                                 char payload_hex[T64_SHA256_HEX_SIZE]) {
  const t64_profile_descriptor *profile = NULL;
  uint8_t profile_digest[T64_DIGEST_SIZE];
  if (fixture == NULL ||
      t64_profile_lookup(fixture->profile_id, &profile) != T64_STATUS_OK ||
      profile == NULL || t64_profile_hash(profile, profile_digest) !=
                             T64_STATUS_OK ||
      strcmp(profile->profile_id, fixture->profile_id) != 0) {
    return 0;
  }
  t64_sha256_hex(profile_digest, profile_hex);
  t64_sha256_hex(profile->asset_sha256, asset_hex);
  t64_sha256_hex(profile->payload_sha256, payload_hex);
  return strcmp(profile_hex, fixture->profile_sha256) == 0 &&
         strcmp(asset_hex, REAL_ASSET_SHA256) == 0 &&
         strcmp(payload_hex, REAL_PAYLOAD_SHA256) == 0;
}

static int real_report_matches_capture(const uint8_t *bytes, size_t length,
                                       const uint8_t *capture,
                                       size_t capture_length,
                                       uint64_t capture_total,
                                       const t64_real_fixture *fixture,
                                       const char *input_digest) {
  t64_json_doc document = {0};
  const t64_json_node *root;
  const t64_json_node *counts;
  const t64_json_node *stop;
  const t64_json_node *log_sha256;
  const char *build_id = t64_build_identity();
  const char *source_revision = t64_source_revision();
  uint64_t log_bytes = 0u;
  uint64_t log_total = 0u;
  uint8_t digest[T64_SHA256_DIGEST_SIZE];
  char digest_hex[T64_SHA256_HEX_SIZE];
  char profile_hex[T64_SHA256_HEX_SIZE];
  char asset_hex[T64_SHA256_HEX_SIZE];
  char payload_hex[T64_SHA256_HEX_SIZE];
  int valid = 0;

  if (bytes == NULL || length == 0u || build_id == NULL ||
      source_revision == NULL || fixture == NULL || input_digest == NULL ||
      !real_profile_identity(fixture, profile_hex, asset_hex, payload_hex) ||
      t64_json_parse(bytes, length, NULL, &document, NULL) != 0) {
    return 0;
  }
  root = document.root;
  counts = t64_json_get(root, "counts");
  stop = t64_json_get(root, "guest_stop");
  log_sha256 = t64_json_get(root, "log_sha256");
  if (counts == NULL || counts->type != T64_JSON_OBJECT ||
      !real_json_string_equals(root, "build_id", build_id) ||
      !real_json_string_equals(root, "source_revision", source_revision) ||
      !real_json_string_equals(root, "profile_id", fixture->profile_id) ||
      !real_json_string_equals(root, "profile_digest", profile_hex) ||
      !real_json_string_equals(root, "fixture_id", fixture->id) ||
      !real_json_string_equals(root, "fixture_sha256", fixture->sha256) ||
      !real_json_string_equals(root, "ipl3_sha256", asset_hex) ||
      !real_json_string_equals(root, "ipl3_payload_sha256",
                               payload_hex) ||
      !real_json_string_equals(root, "input_digest", input_digest) ||
      !real_json_u64(counts, "log_bytes", &log_bytes) ||
      !real_json_u64(counts, "log_bytes_total", &log_total) ||
      log_bytes != (uint64_t)capture_length ||
      capture_total != (uint64_t)capture_length ||
      (log_total != capture_total &&
       !(log_total > capture_total && log_bytes == UINT64_C(4096) &&
         capture_length == 4096u &&
         real_json_string_equals(root, "outcome", "harness-error") &&
         real_json_string_equals(root, "detail", "output-overflow") &&
         real_json_string_equals(stop, "kind", "output-overflow"))) ||
      log_total < log_bytes ||
      capture_length > T64_REAL_RESULT_MAX_BYTES) {
    goto done;
  }
  if (log_sha256 == NULL) {
    goto done;
  }
  if (log_sha256->type == T64_JSON_NULL &&
      log_bytes == 0u && log_total == 0u && capture_length == 0u &&
      capture_total == 0u &&
      real_json_string_equals(root, "outcome", "harness-error") &&
      real_json_string_equals(root, "detail", "host-error") &&
      real_json_string_equals(stop, "kind", "host-error")) {
    /* The producer may know the capture is untrustworthy while its attempted
     * total counter is saturated. Preserve that as an unknown log, not a
     * fabricated exact count or an empty-log digest. */
    valid = 1;
    goto done;
  }
  if (log_sha256->type != T64_JSON_STRING) {
    goto done;
  }
  {
    t64_sha256_ctx hash;
    t64_sha256_init(&hash);
    t64_sha256_update(&hash, capture, capture_length);
    t64_sha256_final(&hash, digest);
  }
  t64_sha256_hex(digest, digest_hex);
  if (real_json_string_equals(root, "log_sha256", digest_hex)) {
    valid = 1;
  }
done:
  t64_json_free(&document);
  return valid;
}

static int real_result_write_atomic(const char *path,
                                    const t64_real_result *result);

static int real_report_decode(const uint8_t *bytes, size_t length,
                              t64_real_result *result) {
  t64_json_doc document = {0};
  const t64_json_node *root;
  const t64_json_node *counts;
  const t64_json_node *stop;
  const t64_json_node *milestones;
  const t64_json_node *item;
  size_t index = 0u;
  int valid = 0;

  if (bytes == NULL || length == 0u || result == NULL ||
      t64_json_parse(bytes, length, NULL, &document, NULL) != 0) {
    return 0;
  }
  root = document.root;
  counts = t64_json_get(root, "counts");
  stop = t64_json_get(root, "guest_stop");
  milestones = t64_json_get(root, "milestones");
  memset(result, 0, sizeof *result);
  result->prelaunch = false;
  if (root == NULL || root->type != T64_JSON_OBJECT || counts == NULL ||
      counts->type != T64_JSON_OBJECT || stop == NULL ||
      stop->type != T64_JSON_OBJECT || milestones == NULL ||
      milestones->type != T64_JSON_ARRAY ||
      milestones->count > T64_REAL_RESULT_MAX_MILESTONES ||
      !real_json_copy_identity(root, "build_id", result->build_id,
                               sizeof result->build_id, &(bool){false}) ||
      !real_json_copy_identity(root, "source_revision",
                               result->source_revision,
                               sizeof result->source_revision,
                               &(bool){false}) ||
      !real_json_copy_identity(root, "profile_id", result->profile_id,
                               sizeof result->profile_id, &(bool){false}) ||
      !real_json_copy_identity(root, "profile_digest",
                               result->profile_digest,
                               sizeof result->profile_digest, &(bool){false}) ||
      !real_json_copy_identity(root, "fixture_id", result->fixture_id,
                               sizeof result->fixture_id, &(bool){false}) ||
      !real_json_copy_identity(root, "fixture_sha256",
                               result->fixture_sha256,
                               sizeof result->fixture_sha256, &(bool){false}) ||
      !real_json_copy_identity(root, "ipl3_sha256", result->ipl3_sha256,
                               sizeof result->ipl3_sha256, &(bool){false}) ||
      !real_json_copy_identity(root, "ipl3_payload_sha256",
                               result->ipl3_payload_sha256,
                               sizeof result->ipl3_payload_sha256,
                               &(bool){false}) ||
      !real_json_copy_identity(root, "input_digest", result->input_digest,
                               sizeof result->input_digest,
                               &result->has_input_digest) ||
      !real_json_copy_identity(root, "log_sha256", result->log_sha256,
                               sizeof result->log_sha256,
                               &result->has_log_sha256) ||
      !real_json_copy_identity(root, "state_digest", result->state_digest,
                               sizeof result->state_digest,
                               &result->has_state_digest) ||
      !real_json_copy_string(t64_json_get(stop, "kind"),
                             result->guest_stop_kind,
                             sizeof result->guest_stop_kind) ||
      !real_json_copy_string(t64_json_get(root, "outcome"), result->outcome,
                             sizeof result->outcome) ||
      !real_json_copy_string(t64_json_get(root, "detail"), result->detail,
                             sizeof result->detail) ||
      !real_json_u64(stop, "bound_tick", &result->bound_tick) ||
      !real_json_u64(root, "guest_tick", &result->guest_tick) ||
      !real_json_u64(root, "instruction_count", &result->instruction_count) ||
      !real_json_u64(counts, "log_bytes", &result->log_bytes) ||
      !real_json_u64(counts, "log_bytes_total", &result->log_bytes_total)) {
    goto done;
  }
  for (item = milestones->first; item != NULL; item = item->next) {
    t64_real_milestone *milestone = &result->milestones[index++];
    if (item->type != T64_JSON_OBJECT ||
        !real_json_copy_string(t64_json_get(item, "kind"), milestone->kind,
                               sizeof milestone->kind) ||
        !real_json_copy_string(t64_json_get(item, "pc"), milestone->pc,
                               sizeof milestone->pc) ||
        !real_json_u64(item, "guest_tick", &milestone->guest_tick)) {
      goto done;
    }
  }
  result->milestone_count = index;
  valid = true;
done:
  t64_json_free(&document);
  return valid;
}

static int real_write_report_override(const char *path, const uint8_t *bytes,
                                      size_t length, const char *detail) {
  t64_real_result result;
  if (!real_report_decode(bytes, length, &result)) return -1;
  (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                 "host-error");
  (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
  (void)snprintf(result.detail, sizeof result.detail, "%s", detail);
  return real_result_write_atomic(path, &result);
}

static int real_result_write_atomic(const char *path,
                                   const t64_real_result *result) {
  char bytes[T64_REAL_RESULT_MAX_BYTES];
  size_t length = 0u;
  if (path == NULL ||
      !t64_real_result_encode(result, bytes, sizeof bytes, &length)) {
    return -1;
  }
  return atomic_write(path, bytes, length);
}

static void real_set_prelaunch(t64_real_result *result, const char *outcome,
                               const char *detail, const char *stop_kind,
                               uint64_t bound_tick) {
  memset(result, 0, sizeof *result);
  result->prelaunch = true;
  (void)snprintf(result->guest_stop_kind, sizeof result->guest_stop_kind,
                 "%s", stop_kind);
  (void)snprintf(result->outcome, sizeof result->outcome, "%s", outcome);
  (void)snprintf(result->detail, sizeof result->detail, "%s", detail);
  result->bound_tick = bound_tick;
}

static int real_schedule_digest(int fd, uint64_t expected_size,
                                char output[T64_REAL_RESULT_HEX_SIZE]) {
  uint8_t raw[REAL_INPUT_MAX_BYTES];
  t64_input_schedule *schedule = NULL;
  t64_input_error input_error;
  size_t total = 0u;
  size_t canonical_length = 0u;
  const uint8_t *canonical;
  t64_sha256_ctx hash;
  uint8_t digest[T64_SHA256_DIGEST_SIZE];
  uint8_t extra;
  if (expected_size == 0u || expected_size > sizeof raw ||
      lseek(fd, 0, SEEK_SET) != 0) {
    return -1;
  }
  while (total < (size_t)expected_size) {
    ssize_t count = read(fd, raw + total, (size_t)expected_size - total);
    if (count < 0 && errno == EINTR) continue;
    if (count <= 0) return -1;
    total += (size_t)count;
  }
  for (;;) {
    ssize_t count = read(fd, &extra, sizeof extra);
    if (count < 0 && errno == EINTR) continue;
    if (count != 0) return -1;
    break;
  }
  if (t64_input_parse(raw, total, &schedule, &input_error) !=
      T64_INPUT_OK) {
    return -1;
  }
  canonical = t64_input_schedule_canonical_json(schedule, &canonical_length);
  if (canonical == NULL || canonical_length == 0u) {
    t64_input_schedule_destroy(schedule);
    return -1;
  }
  t64_sha256_init(&hash);
  t64_sha256_update(&hash, canonical, canonical_length);
  t64_sha256_final(&hash, digest);
  t64_sha256_hex(digest, output);
  t64_input_schedule_destroy(schedule);
  if (lseek(fd, 0, SEEK_SET) != 0) return -1;
  return 0;
}

static int real_fixture_identify_path(const char *path,
                                      const t64_real_fixture **fixture_out,
                                      int *missing_out) {
  uint8_t buffer[16384];
  t64_sha256_ctx hash;
  uint8_t digest[T64_SHA256_DIGEST_SIZE];
  char digest_hex[T64_SHA256_HEX_SIZE];
  struct stat st;
  uint64_t total = 0u;
  int fd;

  if (path == NULL || fixture_out == NULL || missing_out == NULL) return -1;
  *fixture_out = NULL;
  *missing_out = 0;
  fd = open(path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
  if (fd < 0) {
    if (errno == ENOENT || errno == ENOTDIR) *missing_out = 1;
    return -1;
  }
  if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0 ||
      (uint64_t)st.st_size > T64_VERIFIED_FIXTURE_MAX_BYTES) {
    close(fd);
    return -1;
  }
  t64_sha256_init(&hash);
  for (;;) {
    ssize_t count = read(fd, buffer, sizeof buffer);
    if (count < 0 && errno == EINTR) continue;
    if (count < 0 || (uint64_t)count > T64_VERIFIED_FIXTURE_MAX_BYTES - total) {
      close(fd);
      return -1;
    }
    if (count == 0) break;
    t64_sha256_update(&hash, buffer, (size_t)count);
    total += (uint64_t)count;
  }
  if (close(fd) != 0 || total != (uint64_t)st.st_size) return -1;
  t64_sha256_final(&hash, digest);
  t64_sha256_hex(digest, digest_hex);
  *fixture_out = t64_real_fixture_find_bytes((size_t)total, digest_hex);
  return *fixture_out == NULL ? 0 : 1;
}

static int real_result_initialize(t64_real_result *result,
                                  const t64_real_fixture *fixture,
                                  const char *input_digest) {
  const char *build_id = t64_build_identity();
  const char *source_revision = t64_source_revision();
  char profile_hex[T64_SHA256_HEX_SIZE];
  char asset_hex[T64_SHA256_HEX_SIZE];
  char payload_hex[T64_SHA256_HEX_SIZE];
  if (result == NULL || fixture == NULL || build_id == NULL ||
      source_revision == NULL ||
      input_digest == NULL ||
      strlen(build_id) >= sizeof result->build_id ||
      strlen(source_revision) >= sizeof result->source_revision ||
      !real_profile_identity(fixture, profile_hex, asset_hex, payload_hex)) {
    return -1;
  }
  memset(result, 0, sizeof *result);
  (void)snprintf(result->build_id, sizeof result->build_id, "%s", build_id);
  (void)snprintf(result->source_revision, sizeof result->source_revision,
                 "%s", source_revision);
  (void)snprintf(result->profile_id, sizeof result->profile_id, "%s",
                 fixture->profile_id);
  (void)snprintf(result->profile_digest, sizeof result->profile_digest, "%s",
                 profile_hex);
  (void)snprintf(result->fixture_id, sizeof result->fixture_id, "%s",
                 fixture->id);
  (void)snprintf(result->fixture_sha256, sizeof result->fixture_sha256, "%s",
                 fixture->sha256);
  (void)snprintf(result->ipl3_sha256, sizeof result->ipl3_sha256, "%s",
                 asset_hex);
  (void)snprintf(result->ipl3_payload_sha256,
                 sizeof result->ipl3_payload_sha256, "%s", payload_hex);
  (void)snprintf(result->input_digest, sizeof result->input_digest, "%s",
                 input_digest);
  result->has_input_digest = true;
  result->bound_tick = REAL_GUEST_TICKS;
  (void)snprintf(result->guest_stop_kind, sizeof result->guest_stop_kind,
                 "host-error");
  (void)snprintf(result->outcome, sizeof result->outcome, "harness-error");
  (void)snprintf(result->detail, sizeof result->detail, "host-error");
  return 0;
}

static int real_result_set_capture(t64_real_result *result,
                                   const uint8_t *capture,
                                   size_t capture_length,
                                   uint64_t capture_total,
                                   bool capture_valid) {
  uint8_t digest[T64_SHA256_DIGEST_SIZE];
  char digest_hex[T64_SHA256_HEX_SIZE];
  if (result == NULL) return -1;
  result->has_log_sha256 = false;
  result->log_bytes = 0u;
  result->log_bytes_total = 0u;
  if (!capture_valid) return 0;
  if (capture_length > 4096u || capture_total < capture_length ||
      (capture_length != 0u && capture == NULL)) {
    return -1;
  }
  t64_sha256_ctx hash;
  t64_sha256_init(&hash);
  t64_sha256_update(&hash, capture, capture_length);
  t64_sha256_final(&hash, digest);
  t64_sha256_hex(digest, digest_hex);
  (void)snprintf(result->log_sha256, sizeof result->log_sha256, "%s",
                 digest_hex);
  result->has_log_sha256 = true;
  result->log_bytes = (uint64_t)capture_length;
  result->log_bytes_total = capture_total;
  return 0;
}

static int real_write_prelaunch(const char *path, const char *outcome,
                                const char *detail, const char *stop_kind,
                                uint64_t bound_tick) {
  t64_real_result result;
  real_set_prelaunch(&result, outcome, detail, stop_kind, bound_tick);
  return real_result_write_atomic(path, &result);
}

#ifdef T64_ENABLE_PHASE17_LOCAL
static void real_v1_report_init(t64_real_run_v1_report *report,
                                const t64_real_run_v1_expected *expected) {
  static const char empty_sha[] =
      "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
  memset(report, 0, sizeof *report);
  report->identity = expected->identity;
  report->qualifying = expected->qualifying;
  report->wall_ms = expected->wall_ms;
  report->guest_bound = expected->guest_bound;
  report->guest.stop_kind = T64_REAL_RUN_V1_STOP_NONE;
  (void)snprintf(report->guest.log_sha256,
                 sizeof report->guest.log_sha256, "%s", empty_sha);
  report->verdict = T64_REAL_RUN_V1_VERDICT_NOT_OBSERVED;
  report->host_status = T64_REAL_RUN_V1_HOST_IO_ERROR;
}

static void real_v1_report_set_capture(t64_real_run_v1_report *report,
                                       const uint8_t *capture,
                                       size_t capture_length) {
  uint8_t digest[T64_SHA256_DIGEST_SIZE];
  if (capture_length > 0u && capture == NULL) {
    report->guest.log_bytes = 0u;
    report->guest.log_sha256[0] = '\0';
    return;
  }
  t64_sha256_ctx hash;
  t64_sha256_init(&hash);
  t64_sha256_update(&hash, capture, capture_length);
  t64_sha256_final(&hash, digest);
  t64_sha256_hex(digest, report->guest.log_sha256);
  report->guest.log_bytes = (uint64_t)capture_length;
}

static void real_v1_report_set_child(t64_real_run_v1_report *report,
                                     const t64_real_run_v1_child *child) {
  report->progress_known = child->progress_known;
  report->guest_ticks = child->guest_ticks;
  report->retired = child->retired;
  report->trace_lost = child->trace_lost;
  report->stage_count = child->stage_count;
  memcpy(report->stages, child->stages, sizeof report->stages);
  report->guest = child->guest;
  report->report_valid = true;
}

static void real_v1_report_clear_guest(t64_real_run_v1_report *report,
                                       const uint8_t *capture,
                                       size_t capture_length) {
  report->progress_known = false;
  report->guest_ticks = 0u;
  report->retired = 0u;
  report->trace_lost = false;
  report->stage_count = 0u;
  memset(report->stages, 0, sizeof report->stages);
  report->report_valid = false;
  memset(&report->guest, 0, sizeof report->guest);
  report->guest.stop_kind = T64_REAL_RUN_V1_STOP_NONE;
  report->verdict = T64_REAL_RUN_V1_VERDICT_NOT_OBSERVED;
  real_v1_report_set_capture(report, capture, capture_length);
}

static int real_v1_write_outer(const char *path,
                               const t64_real_run_v1_report *report,
                               const t64_real_run_v1_expected *expected,
                               const uint8_t *child, size_t child_length,
                               const uint8_t *capture,
                               size_t capture_length) {
  char bytes[T64_REAL_RUN_V1_MAX_BYTES + 1u];
  size_t length = 0u;
  if (path == NULL || report == NULL || expected == NULL ||
      !t64_real_run_v1_write(
          report, expected, report->report_valid ? child : NULL,
          report->report_valid ? child_length : 0u, capture, capture_length,
          bytes, sizeof bytes, &length) ||
      length > T64_REAL_RUN_V1_MAX_BYTES) {
    return -1;
  }
  return atomic_write(path, bytes, length);
}

static int real_v1_checker_accepts(char *checker, char *report,
                                   char *child, char *capture,
                                   int diagnostic, int long_form,
                                   uint64_t bound) {
  pid_t pid = fork();
  int status = 0;
  if (pid == 0) {
    char result_mode[] = "real-run";
    char option_diagnostic[] = "--diagnostic";
    char option_long_form[] = "--qualifying-long-form";
    char bound_text[24];
    if (diagnostic) {
      char *const args[] = {checker,      result_mode, option_diagnostic,
                            bound_text,   report,      child,
                            capture,      NULL};
      int null_fd;
      (void)snprintf(bound_text, sizeof bound_text, "%llu",
                     (unsigned long long)bound);
      null_fd = open("/dev/null", O_WRONLY);
      if (null_fd >= 0) {
        (void)dup2(null_fd, STDOUT_FILENO);
        (void)dup2(null_fd, STDERR_FILENO);
      }
      execv(checker, args);
      _exit(127);
    }
    if (long_form) {
      char *const args[] = {checker,    result_mode, option_long_form,
                            report,     child,       capture,
                            NULL};
      int null_fd = open("/dev/null", O_WRONLY);
      if (null_fd >= 0) {
        (void)dup2(null_fd, STDOUT_FILENO);
        (void)dup2(null_fd, STDERR_FILENO);
      }
      execv(checker, args);
      _exit(127);
    }
    {
      char *const args[] = {checker, result_mode, report, child, capture, NULL};
      int null_fd = open("/dev/null", O_WRONLY);
      if (null_fd >= 0) {
        (void)dup2(null_fd, STDOUT_FILENO);
        (void)dup2(null_fd, STDERR_FILENO);
      }
      execv(checker, args);
      _exit(127);
    }
  }
  if (pid < 0) return 0;
  while (waitpid(pid, &status, 0) < 0) {
    if (errno == EINTR) continue;
    return 0;
  }
  return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static int real_v1_write_refusal(const sup_args *args, const char *path) {
  static const char empty_sha[] =
      "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
  t64_real_run_v1_expected expected;
  t64_real_run_v1_report report;
  char bytes[T64_REAL_RUN_V1_MAX_BYTES + 1u];
  size_t length = 0u;
  memset(&report, 0, sizeof report);
  if (path == NULL || args == NULL ||
      !real_phase17_expected_init(&expected, args->diagnostic,
                                  args->long_form, args->bound)) {
    fprintf(stderr, "phase17 refusal: unavailable expected build identity\n");
    return -1;
  }
  real_v1_report_init(&report, &expected);
  report.progress_known = true;
  report.guest.stop_kind = T64_REAL_RUN_V1_STOP_REFUSED;
  (void)snprintf(report.guest.log_sha256,
                 sizeof report.guest.log_sha256, "%s", empty_sha);
  report.verdict = T64_REAL_RUN_V1_VERDICT_NOT_OBSERVED;
  report.host_status = T64_REAL_RUN_V1_HOST_REFUSED;
  if (!t64_real_run_v1_write(&report, &expected, NULL, 0u, NULL, 0u,
                             bytes, sizeof bytes, &length)) {
    fprintf(stderr, "phase17 refusal: report failed canonical validation\n");
    return -1;
  }
  if (atomic_write(path, bytes, length) != 0) {
    fprintf(stderr, "phase17 refusal: cannot atomically write result\n");
    return -1;
  }
  return 0;
}

static int real_v1_write_io_error(
    const char *path, const t64_real_run_v1_expected *expected) {
  t64_real_run_v1_report report;
  if (path == NULL || expected == NULL) return -1;
  real_v1_report_init(&report, expected);
  return real_v1_write_outer(path, &report, expected, NULL, 0u, NULL, 0u);
}
#endif

static int real_write_postlaunch_error(const char *path,
                                       const t64_real_result *identities,
                                       const char *stop_kind,
                                       const char *detail,
                                       const uint8_t *capture,
                                       size_t capture_length,
                                       uint64_t capture_total,
                                       bool capture_valid) {
  t64_real_result result;
  if (identities == NULL) return -1;
  result = *identities;
  result.prelaunch = false;
  result.guest_tick = 0u;
  result.instruction_count = 0u;
  result.milestone_count = 0u;
  result.has_state_digest = false;
  if (real_result_set_capture(&result, capture, capture_length,
                              capture_total,
                              capture_valid) != 0) {
    return -1;
  }
  (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind, "%s",
                 stop_kind);
  (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
  (void)snprintf(result.detail, sizeof result.detail, "%s", detail);
  return real_result_write_atomic(path, &result);
}

static int real_clear_cloexec(int fd) {
  int flags = fcntl(fd, F_GETFD);
  return flags >= 0 && fcntl(fd, F_SETFD, flags & ~FD_CLOEXEC) == 0;
}

static int real_test_barrier(const sup_args *args) {
#ifdef T64_SUPERVISOR_TESTING
  if (args->test_ready_fd != 0u) {
    int ready_fd = (int)args->test_ready_fd;
    int gate_fd = (int)args->test_gate_fd;
    uint8_t token = 1u;
    ssize_t count;
    if (write_all(ready_fd, &token, 1u) != 0) {
      close(ready_fd);
      close(gate_fd);
      return -1;
    }
    do {
      count = read(gate_fd, &token, 1u);
    } while (count < 0 && errno == EINTR);
    close(ready_fd);
    close(gate_fd);
    return count == 1 && token == 1u ? 0 : -1;
  }
#else
  (void)args;
#endif
  return 0;
}

#ifdef T64_ENABLE_PHASE17_LOCAL
/* The Phase 17 route has its own closed report protocol. It reuses the real
 * supervisor's verified descriptors and process-group lifecycle, but never
 * interprets the legacy v2 report as Phase 17 evidence. */
static int real_phase17_supervise(const sup_args *args,
                                  const char *self_path) {
  t64_verified_input fixture = {-1, 0u, {0u}, {0}, 0u};
  t64_verified_input input = {-1, 0u, {0u}, {0}, 0u};
  t64_real_run_v1_expected expected;
  t64_real_run_v1_report report;
  t64_real_run_v1_child child;
  workset ws;
  char runner_path[4096];
  char checker_path[4096];
  char result_path_text[4096];
  char fixture_fd_text[24];
  char input_fd_text[24];
  char ticks_text[24];
  char child_bytes[T64_REAL_RUN_V1_MAX_BYTES + 1u];
  uint8_t *capture = NULL;
  size_t capture_length = 0u;
  uint64_t capture_total = 0u;
  long child_length = 0;
  bool capture_valid = false;
  bool child_valid = false;
  bool timed_out = false;
  bool supervisor_signalled = false;
  bool exec_failed = false;
  int exec_pipe[2] = {-1, -1};
  int report_fd = -1;
  int capture_fd = -1;
  int wait_status = -1;
  int exec_error = 0;
  pid_t pid = -1;
  uint64_t start_ms = now_ms();
  uint64_t deadline = 0u;
  struct rlimit limit;
  int exit_code = 1;
#ifdef T64_PHASE17_TESTING
  const bool test_binding = args != NULL && args->real_run_v1_test != 0;
#else
  const bool test_binding = false;
#endif

  memset(&ws, 0, sizeof ws);
  memset(&child, 0, sizeof child);
  if (args == NULL || args->result == NULL || args->meta == NULL ||
      args->work_dir == NULL ||
      !real_phase17_expected_init(&expected, args->diagnostic,
                                  args->long_form, args->bound)) {
    return 1;
  }
  {
    int length = snprintf(result_path_text, sizeof result_path_text, "%s",
                          args->result);
    if (length <= 0 || (size_t)length >= sizeof result_path_text) return 1;
  }
  real_v1_report_init(&report, &expected);
  if (args->profile == NULL ||
      strcmp(args->profile, expected.identity.profile_id) != 0 ||
      args->fixture_id == NULL || args->fixture_sha == NULL ||
      strcmp(args->fixture_sha, expected.identity.rom_sha256) != 0 ||
      args->input_size == 0u ||
      args->input_sha256 == NULL ||
      strcmp(args->input_sha256, expected.identity.input_sha256) != 0 ||
      !real_phase17_input_path_matches(args->input, args->input_size,
                                       expected.identity.input_sha256) ||
      (!test_binding &&
       (strcmp(args->fixture_id, "phase16-libdragon-guest") != 0 ||
        args->input_size != T64_PHASE17_RUN_INPUT_BYTES))
#ifdef T64_PHASE17_TESTING
      || (test_binding &&
          (strcmp(args->fixture_id, T64_PHASE17_TEST_FIXTURE_ID) != 0 ||
           args->input_size != T64_PHASE17_TEST_INPUT_BYTES))
#endif
      ) {
    (void)real_v1_write_refusal(args, args->result);
    return 1;
  }
  {
    const t64_real_fixture *row = NULL;
    int missing = 0;
    if (real_fixture_identify_path(args->fixture, &row, &missing) != 1 ||
        row == NULL || strcmp(row->id, args->fixture_id) != 0 ||
        row->size == 0u ||
        strcmp(row->sha256, expected.identity.rom_sha256) != 0 ||
        t64_verified_input_prepare(args->fixture, row->size, row->sha256,
                                   T64_VERIFIED_FIXTURE_MAX_BYTES,
                                   &fixture) != T64_VERIFIED_INPUT_OK ||
        fixture.size != row->size ||
        strcmp(fixture.sha256_hex, expected.identity.rom_sha256) != 0 ||
        t64_verified_input_prepare(args->input, args->input_size,
                                   expected.identity.input_sha256,
                                   T64_VERIFIED_SCHEDULE_MAX_BYTES,
                                   &input) != T64_VERIFIED_INPUT_OK ||
        input.size != args->input_size ||
        strcmp(input.sha256_hex, expected.identity.input_sha256) != 0) {
      (void)real_v1_write_refusal(args, args->result);
      goto cleanup;
    }
  }
  if (atomic_write_probe(args->result) != 0 ||
      atomic_write_probe(args->meta) != 0 ||
      real_resolve_sibling(self_path, "t64-runner-real", runner_path,
                           sizeof runner_path) != 0 ||
      real_resolve_sibling(self_path, "t64-result-check", checker_path,
                           sizeof checker_path) != 0) {
    (void)real_v1_write_io_error(args->result, &expected);
    goto cleanup;
  }
  {
    int length = snprintf(ws.dir, sizeof ws.dir, "%s/t64phase17.XXXXXX",
                          args->work_dir);
    if (length <= 0 || (size_t)length >= sizeof ws.dir ||
        mkdtemp(ws.dir) == NULL) {
      (void)real_v1_write_io_error(args->result, &expected);
      goto cleanup;
    }
  }
  ws.made_dir = 1;
  (void)snprintf(ws.report, sizeof ws.report, "%s/child-report", ws.dir);
  (void)snprintf(ws.capture, sizeof ws.capture, "%s/capture", ws.dir);
  /* The bounded terminal-trace dump lands in the ignored workset. Set the env
   * var before the fork so the child inherits it through execv; a retained
   * workset (T64_REAL_KEEP_WORKSET=1) keeps the trace-ring file for the
   * diagnostic receipt, and workset_cleanup removes it otherwise. */
  (void)snprintf(ws.trace, sizeof ws.trace, "%s/trace-ring", ws.dir);
  (void)setenv("T64_REAL_TRACE_DUMP", ws.trace, 1);
  report_fd = create_private(ws.report);
  capture_fd = create_private(ws.capture);
  if (report_fd < 0 || capture_fd < 0) {
    (void)real_v1_write_io_error(args->result, &expected);
    goto cleanup;
  }
  close(report_fd);
  report_fd = -1;
  close(capture_fd);
  capture_fd = -1;
  if (pipe(exec_pipe) != 0 ||
      fcntl(exec_pipe[0], F_SETFD, FD_CLOEXEC) != 0 ||
      fcntl(exec_pipe[1], F_SETFD, FD_CLOEXEC) != 0 ||
      fcntl(exec_pipe[0], F_SETFL, O_NONBLOCK) != 0) {
    (void)real_v1_write_io_error(args->result, &expected);
    goto cleanup;
  }
  (void)snprintf(fixture_fd_text, sizeof fixture_fd_text, "%d", fixture.fd);
  (void)snprintf(input_fd_text, sizeof input_fd_text, "%d", input.fd);
  (void)snprintf(ticks_text, sizeof ticks_text, "%llu",
                 (unsigned long long)expected.guest_bound);
  deadline = now_ms() + expected.wall_ms;
  start_ms = now_ms();
  pid = fork();
  if (pid < 0) {
    (void)real_v1_write_io_error(args->result, &expected);
    goto cleanup;
  }
  if (pid == 0) {
    char option_fixture[] = "--fixture-fd";
    char option_input[] = "--input-fd";
    char option_profile[] = "--profile";
    char option_ticks[] = "--guest-ticks";
    char option_v1[] = "--real-run-v1";
    char option_diagnostic[] = "--diagnostic";
    char option_long_form[] = "--qualifying-long-form";
#ifdef T64_PHASE17_TESTING
    char option_test_v1[] = "--real-run-v1-test";
#endif
    char option_one[] = "1";
    char option_profile_id[65];
    char *child_args[16];
    int argi = 0;
    int null_fd;
    child_args[argi++] = runner_path;
    child_args[argi++] = option_fixture;
    child_args[argi++] = fixture_fd_text;
    child_args[argi++] = option_input;
    child_args[argi++] = input_fd_text;
    child_args[argi++] = option_profile;
    child_args[argi++] = option_profile_id;
    child_args[argi++] = option_ticks;
    child_args[argi++] = ticks_text;
#ifdef T64_PHASE17_TESTING
    child_args[argi++] = test_binding ? option_test_v1 : option_v1;
#else
    child_args[argi++] = option_v1;
#endif
    child_args[argi++] = option_one;
    if (args->diagnostic) {
      child_args[argi++] = option_diagnostic;
      child_args[argi++] = option_one;
    }
    if (args->long_form) {
      child_args[argi++] = option_long_form;
      child_args[argi++] = option_one;
    }
    child_args[argi] = NULL;
    (void)snprintf(option_profile_id, sizeof option_profile_id, "%s",
                   expected.identity.profile_id);
    (void)setpgid(0, 0);
    limit.rlim_cur = 0;
    limit.rlim_max = 0;
    (void)setrlimit(RLIMIT_CORE, &limit);
    limit.rlim_cur = (rlim_t)(T64_REAL_RUN_V1_MAX_BYTES + FSIZE_SLACK);
    limit.rlim_max = limit.rlim_cur;
    (void)setrlimit(RLIMIT_FSIZE, &limit);
    null_fd = open("/dev/null", O_RDONLY);
    if (null_fd >= 0) (void)dup2(null_fd, STDIN_FILENO);
    report_fd = open(ws.report, O_WRONLY | O_TRUNC | O_NOFOLLOW);
    capture_fd = open(ws.capture, O_WRONLY | O_TRUNC | O_NOFOLLOW);
    if (report_fd < 0 || capture_fd < 0 ||
        !real_clear_cloexec(fixture.fd) || !real_clear_cloexec(input.fd) ||
        dup2(report_fd, STDOUT_FILENO) < 0 ||
        dup2(capture_fd, STDERR_FILENO) < 0) {
      _exit(126);
    }
    close(report_fd);
    close(capture_fd);
    close(exec_pipe[0]);
    signal(SIGPIPE, SIG_DFL);
    execv(runner_path, child_args);
    exec_error = errno;
    (void)!write(exec_pipe[1], &exec_error, sizeof exec_error);
    _exit(127);
  }
  (void)setpgid(pid, pid);
  close(exec_pipe[1]);
  exec_pipe[1] = -1;
  for (;;) {
    siginfo_t info;
    memset(&info, 0, sizeof info);
    if (waitid(P_PID, (id_t)pid, &info,
               WEXITED | WNOHANG | WNOWAIT) == 0 && info.si_pid == pid) {
      break;
    }
    if (g_term) {
      supervisor_signalled = true;
      break;
    }
    if (now_ms() >= deadline) {
      timed_out = true;
      break;
    }
    {
      struct timespec nap = {0, 2 * 1000 * 1000};
      (void)nanosleep(&nap, NULL);
    }
  }
  (void)kill(-pid, SIGKILL);
  (void)kill(pid, SIGKILL);
  while (waitpid(pid, &wait_status, 0) < 0 && errno == EINTR) {
  }
  pid = -1;
  {
    ssize_t count = read(exec_pipe[0], &exec_error, sizeof exec_error);
    exec_failed = count == (ssize_t)sizeof exec_error;
    close(exec_pipe[0]);
    exec_pipe[0] = -1;
  }
  child_length = read_report(ws.report, (uint8_t *)child_bytes,
                             sizeof child_bytes);
  capture_valid = read_real_capture(ws.capture, &capture, &capture_length,
                                    &capture_total) == 0;
  child_valid = !timed_out && !supervisor_signalled && !exec_failed &&
                WIFEXITED(wait_status) &&
                child_length > 0 &&
                (size_t)child_length <= T64_REAL_RUN_V1_MAX_BYTES &&
                capture_valid && capture_total == (uint64_t)capture_length &&
                t64_real_run_v1_read_child(
                    (const uint8_t *)child_bytes, (size_t)child_length,
                    &expected, &child);
  real_v1_report_init(&report, &expected);
  if (timed_out && WIFSIGNALED(wait_status)) {
    report.host_status = T64_REAL_RUN_V1_HOST_WALL_TIMEOUT;
    report.has_child_signal = true;
    report.child_signal = (uint64_t)WTERMSIG(wait_status);
    real_v1_report_clear_guest(&report, capture_valid ? capture : NULL,
                               capture_valid ? capture_length : 0u);
  } else if (WIFSIGNALED(wait_status) ||
             (WIFEXITED(wait_status) && WEXITSTATUS(wait_status) != 0) ||
             exec_failed || supervisor_signalled) {
    report.host_status = T64_REAL_RUN_V1_HOST_CHILD_EXIT;
    if (WIFSIGNALED(wait_status)) {
      report.has_child_signal = true;
      report.child_signal = (uint64_t)WTERMSIG(wait_status);
    } else if (WIFEXITED(wait_status) && WEXITSTATUS(wait_status) != 0) {
      report.has_child_exit = true;
      report.child_exit = (uint64_t)WEXITSTATUS(wait_status);
    } else {
      report.has_child_exit = true;
      report.child_exit = 127u;
    }
    if (child_valid && child.progress_known &&
        child.guest.stop_kind != T64_REAL_RUN_V1_STOP_NONE) {
      real_v1_report_set_child(&report, &child);
      report.verdict = T64_REAL_RUN_V1_VERDICT_FAIL;
    } else {
      real_v1_report_clear_guest(&report, capture_valid ? capture : NULL,
                                 capture_valid ? capture_length : 0u);
    }
  } else if (WIFEXITED(wait_status) && WEXITSTATUS(wait_status) == 0 &&
             capture_valid && child_valid) {
    real_v1_report_set_child(&report, &child);
    report.has_child_exit = true;
    report.child_exit = 0u;
    report.host_status = child.guest.stop_kind ==
                                 T64_REAL_RUN_V1_STOP_OUTPUT_OVERFLOW
                             ? T64_REAL_RUN_V1_HOST_OUTPUT_OVERFLOW
                             : T64_REAL_RUN_V1_HOST_OK;
    if (child.guest.stop_kind == T64_REAL_RUN_V1_STOP_BREAK) {
      /* A completing diagnostic run is retained as the proven-valid nonpass
       * form (fail + break + completion); pass is reserved for the sealed
       * qualifying contract. */
      report.verdict = expected.qualifying
                           ? T64_REAL_RUN_V1_VERDICT_PASS
                           : T64_REAL_RUN_V1_VERDICT_FAIL;
    } else if (child.guest.stop_kind ==
               T64_REAL_RUN_V1_STOP_GUEST_BOUND) {
      report.verdict = T64_REAL_RUN_V1_VERDICT_TIMEOUT;
    } else if (child.guest.stop_kind != T64_REAL_RUN_V1_STOP_NONE) {
      report.verdict = T64_REAL_RUN_V1_VERDICT_FAIL;
    } else {
      real_v1_report_clear_guest(&report, capture, capture_length);
      report.host_status = T64_REAL_RUN_V1_HOST_INVALID_REPORT;
    }
  } else {
    report.host_status = T64_REAL_RUN_V1_HOST_INVALID_REPORT;
    real_v1_report_clear_guest(&report, capture_valid ? capture : NULL,
                               capture_valid ? capture_length : 0u);
  }
  if (!capture_valid) {
    report.host_status = T64_REAL_RUN_V1_HOST_IO_ERROR;
    report.has_child_exit = false;
    report.has_child_signal = false;
    real_v1_report_clear_guest(&report, NULL, 0u);
  }
  if (real_v1_write_outer(args->result, &report, &expected,
                          (const uint8_t *)child_bytes,
                          child_length > 0 ? (size_t)child_length : 0u,
                          capture_valid ? capture : NULL,
                          capture_valid ? capture_length : 0u) != 0 ||
      !real_v1_checker_accepts(checker_path, result_path_text,
                               ws.report, ws.capture, args->diagnostic,
                               args->long_form, args->bound)) {
    real_v1_report_init(&report, &expected);
    report.host_status = T64_REAL_RUN_V1_HOST_INVALID_REPORT;
    real_v1_report_clear_guest(&report, capture_valid ? capture : NULL,
                               capture_valid ? capture_length : 0u);
    if (real_v1_write_outer(args->result, &report, &expected, NULL, 0u,
                            capture_valid ? capture : NULL,
                            capture_valid ? capture_length : 0u) == 0 &&
        real_v1_checker_accepts(checker_path, result_path_text,
                                ws.report, ws.capture, args->diagnostic,
                                args->long_form, args->bound)) {
      exit_code = 1;
    }
  } else {
    exit_code = report.verdict == T64_REAL_RUN_V1_VERDICT_PASS ? 0 : 1;
  }
  {
    char meta_buffer[1024];
    size_t meta_length = 0u;
    if (build_meta(meta_buffer, sizeof meta_buffer, &meta_length, wait_status,
                   now_ms() - start_ms) == 0) {
      (void)atomic_write(args->meta, meta_buffer, meta_length);
    }
  }

cleanup:
  if (exec_pipe[0] >= 0) close(exec_pipe[0]);
  if (exec_pipe[1] >= 0) close(exec_pipe[1]);
  if (report_fd >= 0) close(report_fd);
  if (capture_fd >= 0) close(capture_fd);
  if (pid > 0) {
    (void)kill(-pid, SIGKILL);
    (void)kill(pid, SIGKILL);
    while (waitpid(pid, &wait_status, 0) < 0 && errno == EINTR) {
    }
  }
  workset_cleanup(&ws);
  free(capture);
  t64_verified_input_release(&fixture);
  t64_verified_input_release(&input);
  return exit_code;
}
#endif

static int real_run_mode(const sup_args *args, const char *self_path) {
  t64_verified_input fixture = {-1, 0u, {0u}, {0}, 0u};
  t64_verified_input input = {-1, 0u, {0u}, {0}, 0u};
  t64_verified_input save_import = {-1, 0u, {0u}, {0}, 0u};
  t64_verified_input replay_play = {-1, 0u, {0u}, {0}, 0u};
  t64_verified_input state_import = {-1, 0u, {0u}, {0}, 0u};
  t64_verified_input_status fixture_status;
  t64_verified_input_status input_status;
  t64_verified_input_status save_import_status;
  const t64_real_fixture *fixture_identity = NULL;
  t64_real_result identities;
  workset ws;
  char canonical_input[T64_REAL_RESULT_HEX_SIZE];
  char runner_path[4096];
  char checker_path[4096];
  char fixture_fd_text[24];
  char input_fd_text[24];
  char video_observation_fd_text[24];
  char audio_observation_fd_text[24];
  char profile_id[64];
  char guest_ticks_text[24];
  char raw_capture_max_bytes_text[24];
  char raw_capture_dir_text[4096];
  char artifact_dir_text[4096];
  char artifact_max_bytes_text[24];
  char save_import_fd_text[24];
  char save_kind_text[24];
  char save_format_text[24];
  char save_export_leaf_text[128];
  char replay_record_text[128];
  char replay_interval_text[24];
  char replay_fd_text[24];
  char replay_report_text[128];
  char state_import_fd_text[24];
  char state_export_text[64];
  char state_export_format_text[64];
#ifdef T64_SUPERVISOR_TESTING
  char advance_step_text[24];
#endif
  char report_bytes[T64_REAL_RESULT_MAX_BYTES + 1u];
  uint8_t *capture = NULL;
  size_t capture_length = 0u;
  uint64_t capture_total = 0u;
  long report_length = 0;
  bool capture_valid = false;
  bool capture_export_failed = false;
  bool report_schema_valid = false;
  bool capture_matches_report = false;
  bool report_valid = false;
  bool process_ok = false;
  int exit_code = 1;
  int wait_status = -1;
  int exec_pipe[2] = {-1, -1};
  int report_fd = -1;
  int capture_fd = -1;
  pid_t pid = -1;
  uint64_t start_ms = now_ms();
  uint64_t deadline = 0u;
  bool wall_backstop = false;
  bool supervisor_signalled = false;
  int fixture_missing = 0;
  int fixture_known;
  int exec_failed = 0;
  int runner_status = 0;
  struct rlimit limit;
#ifdef T64_SUPERVISOR_TESTING
  const char *runner_name = "t64-runner-test";
#else
  const char *runner_name = "t64-runner-real";
#endif

  memset(&ws, 0, sizeof ws);
  raw_capture_dir_text[0] = '\0';
  artifact_dir_text[0] = '\0';
  artifact_max_bytes_text[0] = '\0';
  save_import_fd_text[0] = '\0';
  save_kind_text[0] = '\0';
  save_format_text[0] = '\0';
  save_export_leaf_text[0] = '\0';
  replay_record_text[0] = '\0';
  replay_interval_text[0] = '\0';
  replay_fd_text[0] = '\0';
  replay_report_text[0] = '\0';
  state_import_fd_text[0] = '\0';
  state_export_text[0] = '\0';
  state_export_format_text[0] = '\0';
  if (args->state_export_seen) {
    /* Bounded copies; the grammar is validated by the publisher and the
     * runner in the child before any filesystem effect. */
    const int leaf_length = snprintf(state_export_text,
                                     sizeof state_export_text, "%s",
                                     args->state_export);
    const int format_length = snprintf(state_export_format_text,
                                       sizeof state_export_format_text, "%s",
                                       args->state_export_format);
    if (leaf_length <= 0 || (size_t)leaf_length >= sizeof state_export_text ||
        format_length <= 0 ||
        (size_t)format_length >= sizeof state_export_format_text) {
      (void)real_write_prelaunch(args->result, "harness-error", "usage",
                                 "not-started", args->bound);
      return 1;
    }
  }
  if (args->replay_record_seen || args->replay_report_seen) {
    /* The leaves are copied into bounded buffers; their grammar is validated
     * by the artifact publisher in the child before any filesystem effect. */
    int record_leaf_length = args->replay_record_seen
                            ? snprintf(replay_record_text,
                                       sizeof replay_record_text, "%s",
                                       args->replay_record)
                            : 1;
    int report_leaf_length = args->replay_report_seen
                            ? snprintf(replay_report_text,
                                       sizeof replay_report_text, "%s",
                                       args->replay_report)
                            : 1;
    if (record_leaf_length <= 0 ||
        (size_t)record_leaf_length >= sizeof replay_record_text ||
        report_leaf_length <= 0 ||
        (size_t)report_leaf_length >= sizeof replay_report_text) {
      (void)real_write_prelaunch(args->result, "harness-error", "usage",
                                 "not-started", args->bound);
      return 1;
    }
  }
  if (args->replay_interval_seen) {
    (void)snprintf(replay_interval_text, sizeof replay_interval_text, "%llu",
                   (unsigned long long)args->replay_checkpoint_interval);
  }
  if (args->save_kind_seen) {
    int kind_length = snprintf(save_kind_text, sizeof save_kind_text, "%s",
                               args->save_kind);
    int format_length = snprintf(save_format_text, sizeof save_format_text,
                                 "%s", args->save_format);
    int leaf_length = args->save_export_leaf_seen
                          ? snprintf(save_export_leaf_text,
                                     sizeof save_export_leaf_text, "%s",
                                     args->save_export_leaf)
                          : 1;
    if (kind_length <= 0 || (size_t)kind_length >= sizeof save_kind_text ||
        format_length <= 0 ||
        (size_t)format_length >= sizeof save_format_text || leaf_length <= 0 ||
        (size_t)leaf_length >= sizeof save_export_leaf_text) {
      (void)real_write_prelaunch(args->result, "harness-error", "usage",
                                 "not-started", args->bound);
      return 1;
    }
  }
  if (args->raw_capture_dir_seen) {
    int length = snprintf(raw_capture_dir_text, sizeof raw_capture_dir_text,
                          "%s", args->raw_capture_dir);
    if (length <= 0 || (size_t)length >= sizeof raw_capture_dir_text) {
      (void)real_write_prelaunch(args->result, "harness-error", "usage",
                                 "not-started", args->bound);
      return 1;
    }
  }
  if (args->artifact_dir_seen) {
    int length = snprintf(artifact_dir_text, sizeof artifact_dir_text, "%s",
                          args->artifact_dir);
    if (length <= 0 || (size_t)length >= sizeof artifact_dir_text) {
      (void)real_write_prelaunch(args->result, "harness-error", "usage",
                                 "not-started", args->bound);
      return 1;
    }
    (void)snprintf(artifact_max_bytes_text, sizeof artifact_max_bytes_text,
                   "%llu", (unsigned long long)args->artifact_max_bytes);
  }
  fixture_known = real_fixture_identify_path(args->fixture,
                                             &fixture_identity,
                                             &fixture_missing);
  if (fixture_known != 1 || fixture_identity == NULL) {
    if (fixture_missing) {
#ifdef T64_ENABLE_PHASE17_LOCAL
      if (args->real_run_v1) {
        (void)real_v1_write_refusal(args, args->result);
        goto cleanup;
      }
#endif
      (void)real_write_prelaunch(args->result, "missing-fixture",
                                 "fixture-absent", "not-started",
                                 args->bound);
    } else {
#ifdef T64_ENABLE_PHASE17_LOCAL
      if (args->real_run_v1) {
        (void)real_v1_write_refusal(args, args->result);
        goto cleanup;
      }
#endif
      (void)real_write_prelaunch(args->result, "harness-error", "refusal",
                                 "refused", args->bound);
    }
    goto cleanup;
  }
#ifdef T64_ENABLE_PHASE17_LOCAL
  if (args->real_run_v1) {
    if (strcmp(fixture_identity->id, "phase16-libdragon-guest") != 0 ||
        strcmp(fixture_identity->sha256,
               T64_PHASE17_RUN_ROM_SHA256) != 0 ||
        fixture_identity->size != 131072u || args->profile == NULL ||
        strcmp(args->profile, T64_PHASE17_RUN_PROFILE_ID) != 0 ||
        args->fixture_id == NULL ||
        strcmp(args->fixture_id, fixture_identity->id) != 0 ||
        args->fixture_sha == NULL ||
        strcmp(args->fixture_sha, T64_PHASE17_RUN_ROM_SHA256) != 0 ||
        args->input_size != T64_PHASE17_RUN_INPUT_BYTES ||
        args->input_sha256 == NULL ||
        strcmp(args->input_sha256, T64_PHASE17_RUN_INPUT_SHA256) != 0 ||
        !real_phase17_input_path_ok(args->input)) {
      (void)real_v1_write_refusal(args, args->result);
      goto cleanup;
    }
  } else if (strcmp(fixture_identity->id, "phase16-libdragon-guest") == 0) {
    (void)real_write_prelaunch(args->result, "harness-error", "refusal",
                               "refused", args->bound);
    goto cleanup;
  }
#endif
  if (!args->diagnostic &&
      !(args->long_form &&
        args->bound == T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM) &&
      args->bound > t64_real_fixture_tick_cap(fixture_identity)) {
    /* The per-row cap is checked only after the fixture is identified: the
     * parse-time bound is the ceiling, and only a named long row may use it.
     * A diagnostic measurement may exceed the qualifying row cap up to the
     * parse-time ceiling; the row cap stays the qualifying admission cap. */
    (void)real_write_prelaunch(args->result, "harness-error", "refusal",
                               "refused", args->bound);
    goto cleanup;
  }
  fixture_status = t64_verified_input_prepare(
      args->fixture, fixture_identity->size, fixture_identity->sha256,
      T64_VERIFIED_FIXTURE_MAX_BYTES, &fixture);
  if (fixture_status != T64_VERIFIED_INPUT_OK) {
    if (fixture_status == T64_VERIFIED_INPUT_MISSING) {
      (void)real_write_prelaunch(args->result, "missing-fixture",
                                 "fixture-absent", "not-started",
                                 args->bound);
    } else {
      (void)real_write_prelaunch(args->result, "harness-error", "refusal",
                                 "refused", args->bound);
    }
    goto cleanup;
  }
  input_status = t64_verified_input_prepare(
      args->input, args->input_size, args->input_sha256,
      T64_VERIFIED_SCHEDULE_MAX_BYTES, &input);
  if (input_status != T64_VERIFIED_INPUT_OK ||
      real_schedule_digest(input.fd, args->input_size, canonical_input) != 0 ||
      real_result_initialize(&identities, fixture_identity,
                             canonical_input) != 0) {
    (void)real_write_prelaunch(args->result, "harness-error", "refusal",
                               "refused", args->bound);
    goto cleanup;
  }
  if (args->save_import_seen) {
    /* The import file is copied into an exclusive private snapshot with its
     * exact size and SHA-256 verified, exactly as the schedule input is. */
    save_import_status = t64_verified_input_prepare(
        args->save_import, args->save_import_size, args->save_import_sha256,
        T64_VERIFIED_SAVE_MAX_BYTES, &save_import);
    if (save_import_status != T64_VERIFIED_INPUT_OK) {
      (void)real_write_prelaunch(args->result, "harness-error", "refusal",
                                 "refused", args->bound);
      goto cleanup;
    }
  }
  if (args->replay_play_seen) {
    /* The replay file is copied into an exclusive private snapshot with its
     * exact size and SHA-256 verified, exactly as the schedule input is. */
    t64_verified_input_status replay_status = t64_verified_input_prepare(
        args->replay_play, args->replay_play_size, args->replay_play_sha256,
        (uint64_t)T64_REPLAY_MAX_BYTES, &replay_play);
    if (replay_status != T64_VERIFIED_INPUT_OK) {
      (void)real_write_prelaunch(args->result, "harness-error", "refusal",
                                 "refused", args->bound);
      goto cleanup;
    }
  }
  if (args->state_import_seen) {
    /* The state file is copied into an exclusive private snapshot with its
     * exact size and SHA-256 verified, exactly as the schedule input is; the
     * child never opens the caller path. A snapshot failure is the same
     * refusal the input path reports. */
    t64_verified_input_status state_status = t64_verified_input_prepare(
        args->state_import, args->state_import_size,
        args->state_import_sha256, (uint64_t)T64_VERIFIED_HARNESS_MAX_BYTES,
        &state_import);
    if (state_status != T64_VERIFIED_INPUT_OK) {
      (void)real_write_prelaunch(args->result, "harness-error", "refusal",
                                 "refused", args->bound);
      goto cleanup;
    }
  }
  if (real_test_barrier(args) != 0) {
    (void)real_write_prelaunch(args->result, "harness-error", "refusal",
                               "refused", args->bound);
    goto cleanup;
  }
  start_ms = now_ms();
  if (real_resolve_sibling(self_path, runner_name, runner_path,
                           sizeof runner_path) != 0 ||
      real_resolve_sibling(self_path, "t64-result-check", checker_path,
                           sizeof checker_path) != 0) {
    (void)real_write_prelaunch(args->result, "harness-error", "exec-failed",
                               "not-started", args->bound);
    goto cleanup;
  }
  {
    int length = snprintf(ws.dir, sizeof ws.dir, "%s/t64real.XXXXXX",
                          args->work_dir);
    if (length <= 0 || (size_t)length >= sizeof ws.dir ||
        mkdtemp(ws.dir) == NULL) {
      (void)real_write_prelaunch(args->result, "harness-error", "usage",
                                 "not-started", args->bound);
      goto cleanup;
    }
  }
  ws.made_dir = 1;
  /* The outputs the supervisor writes after the runner may have published an
   * artifact are proven writable before the guest runs (re-check R2 RC-01). A
   * result path that cannot be written leaves no record to refuse with, so the
   * supervisor exits 1 without one; a capture path that cannot be written is a
   * usage refusal at guest tick 0. */
  if (atomic_write_probe(args->result) != 0) {
    goto cleanup;
  }
  if (args->capture_out != NULL &&
      atomic_write_probe(args->capture_out) != 0) {
    (void)real_write_prelaunch(args->result, "harness-error", "usage",
                               "not-started", args->bound);
    goto cleanup;
  }
  (void)snprintf(ws.report, sizeof ws.report, "%s/report", ws.dir);
  (void)snprintf(ws.capture, sizeof ws.capture, "%s/capture", ws.dir);
  report_fd = create_private(ws.report);
  capture_fd = create_private(ws.capture);
  if (report_fd < 0 || capture_fd < 0) {
    (void)real_write_prelaunch(args->result, "harness-error", "usage",
                               "not-started", args->bound);
    goto cleanup;
  }
  close(report_fd);
  report_fd = -1;
  close(capture_fd);
  capture_fd = -1;
  if (real_resolve_sibling(self_path, runner_name, runner_path,
                           sizeof runner_path) != 0) {
    goto before_launch_error;
  }
  if (pipe(exec_pipe) != 0 ||
      fcntl(exec_pipe[0], F_SETFD, FD_CLOEXEC) != 0 ||
      fcntl(exec_pipe[1], F_SETFD, FD_CLOEXEC) != 0 ||
      fcntl(exec_pipe[0], F_SETFL, O_NONBLOCK) != 0) {
    goto before_launch_error;
  }
  (void)snprintf(fixture_fd_text, sizeof fixture_fd_text, "%d", fixture.fd);
  (void)snprintf(input_fd_text, sizeof input_fd_text, "%d", input.fd);
  (void)snprintf(save_import_fd_text, sizeof save_import_fd_text, "%d",
                 save_import.fd);
  (void)snprintf(replay_fd_text, sizeof replay_fd_text, "%d", replay_play.fd);
  (void)snprintf(state_import_fd_text, sizeof state_import_fd_text, "%d",
                 state_import.fd);
  (void)snprintf(video_observation_fd_text,
                 sizeof video_observation_fd_text, "%llu",
                 (unsigned long long)args->video_observation_fd);
  (void)snprintf(audio_observation_fd_text,
                 sizeof audio_observation_fd_text, "%llu",
                 (unsigned long long)args->audio_observation_fd);
  (void)snprintf(profile_id, sizeof profile_id, "%s",
                 fixture_identity->profile_id);
  (void)snprintf(guest_ticks_text, sizeof guest_ticks_text, "%llu",
                 (unsigned long long)args->bound);
  if (args->raw_capture_dir_seen) {
    (void)snprintf(raw_capture_max_bytes_text,
                   sizeof raw_capture_max_bytes_text, "%llu",
                   (unsigned long long)args->raw_capture_max_bytes);
  }
#ifdef T64_SUPERVISOR_TESTING
  (void)snprintf(advance_step_text, sizeof advance_step_text, "%llu",
                 (unsigned long long)args->advance_step);
#endif
  deadline = args->wall_ms > UINT64_MAX - start_ms
                 ? UINT64_MAX
                 : start_ms + args->wall_ms;
  pid = fork();
  if (pid < 0) goto before_launch_error;
  if (pid == 0) {
    int devnull;
    char option_fixture[] = "--fixture-fd";
    char option_input[] = "--input-fd";
    char option_profile[] = "--profile";
    char option_ticks[] = "--guest-ticks";
#ifdef T64_SUPERVISOR_TESTING
    char option_advance_step[] = "--advance-step";
#endif
    char option_video_observation[] = "--video-observation-fd";
    char option_audio_observation[] = "--audio-observation-fd";
    char option_raw_capture_dir[] = "--raw-capture-dir";
    char option_raw_capture_max_bytes[] = "--raw-capture-max-bytes";
    char option_artifact_dir[] = "--artifact-dir";
    char option_artifact_max_bytes[] = "--artifact-max-bytes";
    char option_save_import_fd[] = "--save-import-fd";
    char option_save_kind[] = "--save-kind";
    char option_save_format[] = "--save-format";
    char option_save_export_leaf[] = "--save-export-leaf";
    char option_replay_record[] = "--replay-record";
    char option_replay_interval[] = "--replay-checkpoint-interval";
    char option_replay_fd[] = "--replay-fd";
    char option_replay_report[] = "--replay-report";
    char option_state_export[] = "--state-export";
    char option_state_export_format[] = "--state-export-format";
    char option_state_import_fd[] = "--state-import-fd";
    char *child_args[T64_SUP_CHILD_ARGS_CAPACITY];
    child_argv_list argv_builder = {child_args, 0u, T64_SUP_CHILD_ARGS_CAPACITY};
    bool argv_ok = true;
#ifdef T64_SUPERVISOR_TESTING
    if (args->test_fault != NULL &&
        strcmp(args->test_fault, "argv-capacity-exhausted") == 0) {
      /* Test fault: shrink the capacity so the checked push must refuse. */
      argv_builder.capacity = 8u;
    }
#endif
    argv_ok = argv_ok && child_argv_push(&argv_builder, runner_path);
    argv_ok = argv_ok && child_argv_push(&argv_builder, option_fixture);
    argv_ok = argv_ok && child_argv_push(&argv_builder, fixture_fd_text);
    argv_ok = argv_ok && child_argv_push(&argv_builder, option_input);
    argv_ok = argv_ok && child_argv_push(&argv_builder, input_fd_text);
    argv_ok = argv_ok && child_argv_push(&argv_builder, option_profile);
    argv_ok = argv_ok && child_argv_push(&argv_builder, profile_id);
    argv_ok = argv_ok && child_argv_push(&argv_builder, option_ticks);
    argv_ok = argv_ok && child_argv_push(&argv_builder, guest_ticks_text);
#ifdef T64_SUPERVISOR_TESTING
    if (args->advance_step_seen) {
      argv_ok = argv_ok && child_argv_push(&argv_builder, option_advance_step);
      argv_ok = argv_ok && child_argv_push(&argv_builder, advance_step_text);
    }
#endif
    if (args->video_observation_fd != 0u) {
      argv_ok = argv_ok &&
                child_argv_push(&argv_builder, option_video_observation);
      argv_ok = argv_ok &&
                child_argv_push(&argv_builder, video_observation_fd_text);
    }
    if (args->audio_observation_fd != 0u) {
      argv_ok = argv_ok &&
                child_argv_push(&argv_builder, option_audio_observation);
      argv_ok = argv_ok &&
                child_argv_push(&argv_builder, audio_observation_fd_text);
    }
    if (args->raw_capture_dir_seen) {
      argv_ok = argv_ok &&
                child_argv_push(&argv_builder, option_raw_capture_dir);
      argv_ok = argv_ok &&
                child_argv_push(&argv_builder, raw_capture_dir_text);
      argv_ok = argv_ok &&
                child_argv_push(&argv_builder, option_raw_capture_max_bytes);
      argv_ok = argv_ok &&
                child_argv_push(&argv_builder, raw_capture_max_bytes_text);
    }
    if (args->artifact_dir_seen) {
      argv_ok = argv_ok && child_argv_push(&argv_builder, option_artifact_dir);
      argv_ok = argv_ok && child_argv_push(&argv_builder, artifact_dir_text);
      argv_ok = argv_ok &&
                child_argv_push(&argv_builder, option_artifact_max_bytes);
      argv_ok = argv_ok &&
                child_argv_push(&argv_builder, artifact_max_bytes_text);
    }
    if (args->state_import_seen) {
      /* state import flags 2: the verified snapshot descriptor */
      argv_ok = argv_ok &&
                child_argv_push(&argv_builder, option_state_import_fd);
      argv_ok = argv_ok &&
                child_argv_push(&argv_builder, state_import_fd_text);
    }
    if (args->state_export_seen) {
      /* state export flags 4: the leaf 2 and the format 2 */
      argv_ok = argv_ok && child_argv_push(&argv_builder, option_state_export);
      argv_ok = argv_ok && child_argv_push(&argv_builder, state_export_text);
      argv_ok = argv_ok &&
                child_argv_push(&argv_builder, option_state_export_format);
      argv_ok = argv_ok &&
                child_argv_push(&argv_builder, state_export_format_text);
    }
    if (args->save_kind_seen) {
      /* save flags 8: import descriptor 2, kind 2, format 2, export leaf 2;
       * the import and the leaf only when present. */
      if (args->save_import_seen) {
        argv_ok = argv_ok &&
                  child_argv_push(&argv_builder, option_save_import_fd);
        argv_ok = argv_ok &&
                  child_argv_push(&argv_builder, save_import_fd_text);
      }
      argv_ok = argv_ok && child_argv_push(&argv_builder, option_save_kind);
      argv_ok = argv_ok && child_argv_push(&argv_builder, save_kind_text);
      argv_ok = argv_ok && child_argv_push(&argv_builder, option_save_format);
      argv_ok = argv_ok && child_argv_push(&argv_builder, save_format_text);
      if (args->save_export_leaf_seen) {
        argv_ok = argv_ok &&
                  child_argv_push(&argv_builder, option_save_export_leaf);
        argv_ok = argv_ok &&
                  child_argv_push(&argv_builder, save_export_leaf_text);
      }
    }
    if (args->replay_record_seen) {
      /* replay flags 8: record leaf 2 and interval 2, or the descriptor 2 and
       * the report leaf 2, only when present. */
      argv_ok = argv_ok && child_argv_push(&argv_builder, option_replay_record);
      argv_ok = argv_ok && child_argv_push(&argv_builder, replay_record_text);
      argv_ok = argv_ok &&
                child_argv_push(&argv_builder, option_replay_interval);
      argv_ok = argv_ok && child_argv_push(&argv_builder, replay_interval_text);
    }
    if (args->replay_play_seen) {
      argv_ok = argv_ok && child_argv_push(&argv_builder, option_replay_fd);
      argv_ok = argv_ok && child_argv_push(&argv_builder, replay_fd_text);
      argv_ok = argv_ok && child_argv_push(&argv_builder, option_replay_report);
      argv_ok = argv_ok && child_argv_push(&argv_builder, replay_report_text);
    }
    if (!argv_ok) {
      /* Exhausted capacity ends the child before exec with no guest run. */
      _exit(126);
    }
    child_args[argv_builder.count] = NULL;
    setpgid(0, 0);
    limit.rlim_cur = 0;
    limit.rlim_max = 0;
    (void)setrlimit(RLIMIT_CORE, &limit);
    /* Exact write backstop (K9): with the artifact pair the limit is the
     * declared maximum plus the slack, nothing else; otherwise it stays at
     * the report cap plus the slack. The report and the capture stay bounded
     * by their own caps in either configuration. */
    limit.rlim_cur =
        args->artifact_dir_seen
            ? (rlim_t)(args->artifact_max_bytes + FSIZE_SLACK)
            : (rlim_t)(T64_REAL_RESULT_MAX_BYTES + FSIZE_SLACK);
    limit.rlim_max = limit.rlim_cur;
    (void)setrlimit(RLIMIT_FSIZE, &limit);
    devnull = open("/dev/null", O_RDONLY);
    if (devnull >= 0) (void)dup2(devnull, STDIN_FILENO);
    report_fd = open(ws.report, O_WRONLY | O_TRUNC | O_NOFOLLOW);
    capture_fd = open(ws.capture, O_WRONLY | O_TRUNC | O_NOFOLLOW);
    if (report_fd < 0 || capture_fd < 0 ||
        !real_clear_cloexec(fixture.fd) || !real_clear_cloexec(input.fd) ||
        (args->save_import_seen && !real_clear_cloexec(save_import.fd)) ||
        (args->replay_play_seen && !real_clear_cloexec(replay_play.fd)) ||
        (args->state_import_seen && !real_clear_cloexec(state_import.fd)) ||
        (args->video_observation_fd != 0u &&
         !real_clear_cloexec((int)args->video_observation_fd)) ||
        (args->audio_observation_fd != 0u &&
         !real_clear_cloexec((int)args->audio_observation_fd)) ||
        dup2(report_fd, STDOUT_FILENO) < 0 ||
        dup2(capture_fd, STDERR_FILENO) < 0) {
      _exit(126);
    }
#ifdef T64_SUPERVISOR_TESTING
    if (args->test_fault != NULL &&
        strcmp(args->test_fault, "argv-capacity-exhausted") != 0 &&
        setenv("T64_REAL_RUNNER_TEST_FAULT", args->test_fault, 1) != 0) {
      _exit(126);
    }
#endif
    close(report_fd);
    close(capture_fd);
    close(exec_pipe[0]);
    signal(SIGPIPE, SIG_DFL);
    execv(runner_path, child_args);
    {
      int exec_error = errno;
      (void)!write(exec_pipe[1], &exec_error, sizeof exec_error);
    }
    _exit(127);
  }
  (void)setpgid(pid, pid);
  close(exec_pipe[1]);
  exec_pipe[1] = -1;
  identities.bound_tick = args->bound;
  for (;;) {
    siginfo_t info;
    memset(&info, 0, sizeof info);
    if (waitid(P_PID, (id_t)pid, &info,
               WEXITED | WNOHANG | WNOWAIT) == 0 && info.si_pid == pid) {
      break;
    }
    if (g_term) {
      supervisor_signalled = true;
      break;
    }
    if (now_ms() >= deadline) {
      wall_backstop = true;
      break;
    }
    {
      struct timespec nap = {0, 2 * 1000 * 1000};
      (void)nanosleep(&nap, NULL);
    }
  }
  (void)kill(-pid, SIGKILL);
  (void)kill(pid, SIGKILL);
  while (waitpid(pid, &wait_status, 0) < 0 && errno == EINTR) {
  }
  pid = -1;
  if (WIFEXITED(wait_status)) {
    runner_status = WEXITSTATUS(wait_status);
  }
  {
    int error_number = 0;
    if (read(exec_pipe[0], &error_number, sizeof error_number) ==
        (ssize_t)sizeof error_number) {
      exec_failed = 1;
    }
    close(exec_pipe[0]);
    exec_pipe[0] = -1;
  }
  report_length = read_report(ws.report, (uint8_t *)report_bytes,
                              sizeof report_bytes);
  capture_valid = read_real_capture(ws.capture, &capture, &capture_length,
                                    &capture_total) == 0;
  report_valid = false;
  if (report_length > 0 &&
      (size_t)report_length <= T64_REAL_RESULT_MAX_BYTES && capture_valid) {
    report_schema_valid =
        real_checker_accepts(checker_path, ws.report);
    if (report_schema_valid) {
      capture_matches_report = real_report_matches_capture(
          (const uint8_t *)report_bytes, (size_t)report_length, capture,
          capture_length, capture_total, fixture_identity, canonical_input);
    }
    report_valid = report_schema_valid && capture_matches_report;
  }
  process_ok = !wall_backstop && !supervisor_signalled && !exec_failed &&
               WIFEXITED(wait_status) && runner_status == 0;
  if (args->capture_out != NULL && capture_valid &&
      atomic_write(args->capture_out, capture, capture_length) != 0) {
    capture_export_failed = true;
  }
  if (process_ok && report_valid && capture_valid &&
      !capture_export_failed) {
    if (atomic_write(args->result, report_bytes, (size_t)report_length) == 0) {
      exit_code = 0;
    }
  } else if (!wall_backstop && !supervisor_signalled && !exec_failed &&
             WIFEXITED(wait_status) && runner_status != 0 && report_valid &&
             capture_valid &&
             real_write_report_override(
                 args->result, (const uint8_t *)report_bytes,
                 (size_t)report_length, "runner-exit-nonzero") == 0) {
    exit_code = 1;
  } else if (capture_export_failed && report_valid && capture_valid &&
             real_write_report_override(args->result,
                                        (const uint8_t *)report_bytes,
                                        (size_t)report_length,
                                        "host-error") == 0) {
    exit_code = 1;
  } else {
    const char *kind = "host-error";
    const char *detail = "host-error";
    if (capture_export_failed) detail = "host-error";
    else if (wall_backstop) detail = "wall-backstop";
    else if (supervisor_signalled) detail = "supervisor-signalled";
    else if (exec_failed) detail = "exec-failed";
    else if (WIFSIGNALED(wait_status)) detail = "runner-signalled";
    else if (WIFEXITED(wait_status) && runner_status != 0)
      detail = "runner-exit-nonzero";
    else if (report_length == 0) {
      kind = "report-error";
      detail = "no-result";
    } else if (report_length < 0 ||
               (size_t)report_length > T64_REAL_RESULT_MAX_BYTES) {
      kind = "report-error";
      detail = "report-invalid";
    } else if (!capture_valid ||
               (report_schema_valid && !capture_matches_report)) {
      kind = "report-error";
      detail = "capture-invalid";
    } else {
      kind = "report-error";
      detail = "report-invalid";
    }
    if (real_write_postlaunch_error(args->result, &identities, kind, detail,
                                    capture, capture_length,
                                    capture_total,
                                    capture_valid) == 0) {
      exit_code = 1;
    }
  }
  {
    /* A run-meta that cannot be written fails the run closed (exit status 1,
     * the result record is untouched): a caller must never take a missing or a
     * stale meta.json at the same path for the meta of this run. */
    char meta_buffer[1024];
    size_t meta_length = 0u;
    if (build_meta(meta_buffer, sizeof meta_buffer, &meta_length, wait_status,
                   now_ms() - start_ms) != 0 ||
        atomic_write(args->meta, meta_buffer, meta_length) != 0) {
      fprintf(stderr, "t64-supervisor: cannot write run-meta\n");
      if (exit_code == 0) exit_code = 1;
    }
  }
  goto cleanup;

before_launch_error:
  (void)real_write_prelaunch(args->result, "harness-error", "exec-failed",
                             "not-started", args->bound);
  goto cleanup;

cleanup:
  if (exec_pipe[0] >= 0) close(exec_pipe[0]);
  if (exec_pipe[1] >= 0) close(exec_pipe[1]);
  if (report_fd >= 0) close(report_fd);
  if (capture_fd >= 0) close(capture_fd);
  if (pid > 0) {
    (void)kill(-pid, SIGKILL);
    (void)kill(pid, SIGKILL);
    while (waitpid(pid, &wait_status, 0) < 0 && errno == EINTR) {
    }
  }
  workset_cleanup(&ws);
  free(capture);
  t64_verified_input_release(&fixture);
  t64_verified_input_release(&input);
  t64_verified_input_release(&save_import);
  t64_verified_input_release(&replay_play);
  t64_verified_input_release(&state_import);
  return exit_code;
}

int main(int argc, char **argv) {
  sup_args a;
  t64_observation o;
  t64_verdict v;
  workset ws;
  char fixture_digest[T64_SHA256_HEX_SIZE];
  char log_digest[T64_SHA256_HEX_SIZE];
  char profile_hash[T64_SHA256_HEX_SIZE];
  int have_fixture_digest = 0;
  int have_log_digest = 0;
  const char *result_path;
  const char *meta_path;
  uint8_t *capture = NULL;
  uint8_t repbuf[REPORT_MAX_BYTES + 1u];
  int wait_status = -1;
  uint64_t t_start = now_ms();
  char resbuf[2048];
  char metabuf[1024];
  size_t reslen = 0;
  size_t metalen = 0;
  const char *fixture_id_out = "none";
  const char *stop_reason = "none";
  uint64_t guest_tick = 0;
  t64_sha256_ctx sctx;
  uint8_t sdig[T64_SHA256_DIGEST_SIZE];
  struct sigaction sa;
  int parse_rc;
  pid_t pid = -1;

  memset(&a, 0, sizeof a);
  memset(&o, 0, sizeof o);
  memset(&ws, 0, sizeof ws);
  result_path = find_opt_value(argc, argv, "--result");
  meta_path = find_opt_value(argc, argv, "--meta");


  memset(&sa, 0, sizeof sa);
  sa.sa_handler = on_term; /* no SA_RESTART: waitpid polling still wakes */
  sigemptyset(&sa.sa_mask);
  sigaction(SIGTERM, &sa, NULL);
  sigaction(SIGINT, &sa, NULL);
  signal(SIGPIPE, SIG_IGN);

  t64_sha256_init(&sctx);
  t64_sha256_update(&sctx, PROFILE_DESCRIPTOR, sizeof PROFILE_DESCRIPTOR - 1u);
  t64_sha256_final(&sctx, sdig);
  t64_sha256_hex(sdig, profile_hash);

  parse_rc = parse_args(argc, argv, &a);
  if (a.real_mode) {
    if (parse_rc != 0) {
      if (result_path != NULL) {
#ifdef T64_ENABLE_PHASE17_LOCAL
        if (a.real_run_v1) {
          (void)real_v1_write_refusal(&a, result_path);
        } else
#endif
        {
        (void)real_write_prelaunch(result_path, "harness-error", "usage",
                                   "not-started", REAL_GUEST_TICKS);
        }
      }
      return 2;
    }
#ifdef T64_ENABLE_PHASE17_LOCAL
    if (a.real_run_v1) return real_phase17_supervise(&a, argv[0]);
#endif
    return real_run_mode(&a, argv[0]);
  }
  if (parse_rc != 0) {
    o.usage_error = 1;
  } else {
    fixture_id_out = a.fixture_id;
    o.bound = a.bound;
    o.log_limit = a.log_limit;
    o.expect_pass = a.expect_pass;
    o.fixture = check_fixture(a.fixture, a.fixture_sha, fixture_digest,
                              &have_fixture_digest);
  }

  if (!o.usage_error && o.fixture == T64_FIX_OK) {
    int ep[2];
    /* Every runner argument lives in this block's own storage, so building
     * the argv cannot fail or silently truncate it (IN-02). */
    char *child_argv[64];
    char opt_fixture[] = "--fixture";
    char opt_bound[] = "--bound";
    char opt_limit[] = "--log-limit";
    char opt_report[] = "--report";
    char opt_capture[] = "--capture";
    char fixture_s[4096];
    char bound_s[24];
    char limit_s[24];
    int nargv = 0;
    int i;
    int outfd;
    int errfd;
    int n;
    struct rlimit rl;
    uint64_t deadline;
    int status = 0;

    if (a.runner_argc > 50) {
      o.usage_error = 1;
      goto classified;
    }
    n = snprintf(ws.dir, sizeof ws.dir, "%s/t64sup.XXXXXX", a.work_dir);
    if (n <= 0 || (size_t)n >= sizeof ws.dir || mkdtemp(ws.dir) == NULL) {
      o.usage_error = 1;
      goto classified;
    }
    ws.made_dir = 1;
    snprintf(ws.report, sizeof ws.report, "%s/report", ws.dir);
    snprintf(ws.capture, sizeof ws.capture, "%s/capture", ws.dir);
    snprintf(ws.out, sizeof ws.out, "%s/stdout", ws.dir);
    snprintf(ws.err, sizeof ws.err, "%s/stderr", ws.dir);
    {
      int rfd = create_private(ws.report);
      int cfd = create_private(ws.capture);
      outfd = create_private(ws.out);
      errfd = create_private(ws.err);
      if (rfd < 0 || cfd < 0 || outfd < 0 || errfd < 0) {
        o.usage_error = 1;
        goto classified;
      }
      close(rfd);
      close(cfd);
    }
    n = snprintf(fixture_s, sizeof fixture_s, "%s", a.fixture);
    if (n <= 0 || (size_t)n >= sizeof fixture_s) {
      o.usage_error = 1;
      goto classified;
    }
    snprintf(bound_s, sizeof bound_s, "%llu", (unsigned long long)a.bound);
    snprintf(limit_s, sizeof limit_s, "%llu", (unsigned long long)a.log_limit);
    for (i = 0; i < a.runner_argc; i++) {
      child_argv[nargv++] = a.runner_argv[i];
    }
    child_argv[nargv++] = opt_fixture;
    child_argv[nargv++] = fixture_s;
    child_argv[nargv++] = opt_bound;
    child_argv[nargv++] = bound_s;
    child_argv[nargv++] = opt_limit;
    child_argv[nargv++] = limit_s;
    child_argv[nargv++] = opt_report;
    child_argv[nargv++] = ws.report;
    child_argv[nargv++] = opt_capture;
    child_argv[nargv++] = ws.capture;
    child_argv[nargv] = NULL;

    if (pipe(ep) != 0 || fcntl(ep[0], F_SETFD, FD_CLOEXEC) != 0 ||
        fcntl(ep[1], F_SETFD, FD_CLOEXEC) != 0 ||
        fcntl(ep[0], F_SETFL, O_NONBLOCK) != 0) {
      o.usage_error = 1;
      goto classified;
    }
    {
      /* WR-05: saturate, so a huge --wall-ms cannot wrap the deadline below
       * the current time and turn a valid run into wall-backstop. */
      uint64_t start = now_ms();
      deadline = a.wall_ms > UINT64_MAX - start ? UINT64_MAX : start + a.wall_ms;
    }
    pid = fork();
    if (pid < 0) {
      close(ep[0]);
      close(ep[1]);
      o.usage_error = 1;
      goto classified;
    }
    if (pid == 0) {
      int devnull;
      int e;
      setpgid(0, 0);
      rl.rlim_cur = 0;
      rl.rlim_max = 0;
      setrlimit(RLIMIT_CORE, &rl);
      rl.rlim_cur = (rlim_t)(a.log_limit + FSIZE_SLACK);
      rl.rlim_max = rl.rlim_cur;
      setrlimit(RLIMIT_FSIZE, &rl);
      devnull = open("/dev/null", O_RDONLY);
      if (devnull >= 0) {
        dup2(devnull, 0);
      }
      dup2(outfd, 1);
      dup2(errfd, 2);
      signal(SIGPIPE, SIG_DFL);
      execvp(child_argv[0], child_argv);
      e = errno;
      (void)!write(ep[1], &e, sizeof e);
      _exit(127);
    }
    setpgid(pid, pid); /* both sides, to avoid the race */
    close(ep[1]);
    close(outfd);
    close(errfd);
    o.launched = 1;
    for (;;) {
      siginfo_t si;
      memset(&si, 0, sizeof si);
      /* WNOWAIT leaves an exited runner as a zombie, so its pid, and with it
       * the process group id, cannot be reused before the group is killed. */
      if (waitid(P_PID, (id_t)pid, &si, WEXITED | WNOHANG | WNOWAIT) == 0 &&
          si.si_pid == pid) {
        break;
      }
      if (g_term) {
        o.supervisor_signalled = 1;
        break;
      }
      if (now_ms() >= deadline) {
        o.wall_backstop = 1;
        break;
      }
      {
        struct timespec nap = {0, 2 * 1000 * 1000};
        nanosleep(&nap, NULL);
      }
    }
    /* WR-04: kill the runner's whole process group on every path, including
     * a normal exit, before the report and capture are read, so no
     * descendant survives the run or writes to its files after they are
     * read. ESRCH (nothing left in the group) is expected and ignored. */
    (void)kill(-pid, SIGKILL);
    (void)kill(pid, SIGKILL);
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
    }
    wait_status = status;
    {
      int e = 0;
      if (read(ep[0], &e, sizeof e) == (ssize_t)sizeof e) {
        o.exec_failed = 1;
      }
    }
    close(ep[0]);
    if (WIFEXITED(status)) {
      o.wait_state = T64_WAIT_EXITED;
      o.exit_code = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
      o.wait_state = T64_WAIT_SIGNALLED;
    }

    /* Read the report and the capture only when they could matter. */
    {
      long rl2 = read_report(ws.report, repbuf, sizeof repbuf);
      t64_report rep;
      if (rl2 < 0) {
        o.report_unreadable = 1;
      }
      o.report_len = rl2 > 0 ? (size_t)rl2 : 0;
      if (o.report_len > 0) {
        if (t64_parse_report(repbuf, o.report_len, &rep)) {
          o.stop = rep.stop;
          o.guest_tick = rep.guest_tick;
          o.log_bytes_total = rep.log_bytes_total;
        } else {
          o.report_malformed = 1;
        }
      }
    }
    if (read_capture(ws.capture, a.log_limit, &capture, &o.capture_len) != 0) {
      o.capture_unreadable = 1;
    }
    o.capture = capture;
  }
classified:
  t64_classify(&o, &v);
  if (v.guest_data) {
    t64_sha256_ctx lc;
    uint8_t ld[T64_SHA256_DIGEST_SIZE];
    t64_sha256_init(&lc);
    t64_sha256_update(&lc, o.capture != NULL ? o.capture : (const uint8_t *)"",
                      o.capture_len);
    t64_sha256_final(&lc, ld);
    t64_sha256_hex(ld, log_digest);
    have_log_digest = 1;
    stop_reason =
        o.stop == T64_REPORT_STOP_HALT ? "guest-halt" : "guest-bound";
    guest_tick = o.guest_tick;
  }

  if (a.capture_out != NULL && o.capture != NULL && !o.usage_error) {
    (void)atomic_write(a.capture_out, o.capture, o.capture_len);
  }
  if (result_path == NULL) {
    fprintf(stderr, "t64-supervisor: usage error (no --result)\n");
    workset_cleanup(&ws);
    free(capture);
    return 1;
  }
  if (build_result(resbuf, sizeof resbuf, &reslen, &v, fixture_id_out,
                   have_fixture_digest ? fixture_digest : NULL,
                   have_log_digest ? log_digest : NULL, stop_reason,
                   guest_tick, profile_hash) != 0 ||
      atomic_write(result_path, resbuf, reslen) != 0) {
    fprintf(stderr, "t64-supervisor: cannot write the result\n");
    workset_cleanup(&ws);
    free(capture);
    return 1;
  }
  if (meta_path != NULL &&
      (build_meta(metabuf, sizeof metabuf, &metalen, wait_status,
                  now_ms() - t_start) != 0 ||
       atomic_write(meta_path, metabuf, metalen) != 0)) {
    fprintf(stderr, "t64-supervisor: cannot write run-meta\n");
  }
  fprintf(stderr, "t64-supervisor: outcome=%s detail=%s\n",
          t64_outcome_name(v.outcome), t64_detail_name(v.detail));
  workset_cleanup(&ws);
  free(capture);
  return v.exit_code;
}
