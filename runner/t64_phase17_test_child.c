/* Inert test-only child for the Phase 17 host lifecycle. It does not open or
 * execute the inherited fixture and never creates or advances a machine. */
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

#include "t64_phase17_test_binding.h"
#include "t64_sha256.h"

static int write_all(int fd, const void *bytes, size_t length) {
  const unsigned char *cursor = (const unsigned char *)bytes;
  while (length > 0u) {
    ssize_t count = write(fd, cursor, length);
    if (count < 0 && errno == EINTR) continue;
    if (count <= 0) return -1;
    cursor += (size_t)count;
    length -= (size_t)count;
  }
  return 0;
}

static void set_sha(const uint8_t *bytes, size_t length, char output[65]) {
  uint8_t digest[T64_SHA256_DIGEST_SIZE];
  t64_sha256_ctx hash;
  t64_sha256_init(&hash);
  t64_sha256_update(&hash, bytes, length);
  t64_sha256_final(&hash, digest);
  t64_sha256_hex(digest, output);
}

static int write_pid_file(void) {
  const char *path = getenv("T64_PHASE17_TEST_CHILD_PID_FILE");
  FILE *file;
  if (path == NULL || path[0] == '\0') return -1;
  file = fopen(path, "w");
  if (file == NULL) return -1;
  if (fprintf(file, "%ld\n", (long)getpid()) < 0 || fclose(file) != 0) {
    return -1;
  }
  return 0;
}

int main(int argc, char **argv) {
  static const uint8_t short_capture[] = "authored inert child\n";
  const char *mode = getenv("T64_PHASE17_TEST_CHILD_MODE");
  t64_real_run_v1_expected expected;
  t64_real_run_v1_child child;
  char report[T64_REAL_RUN_V1_MAX_BYTES + 1u];
  uint8_t large_capture[T64_REAL_RUN_V1_MAX_LOG_BYTES];
  size_t report_length = 0u;
  const uint8_t *capture = short_capture;
  size_t capture_length = sizeof short_capture - 1u;
  int i;
  int test_mode_seen = 0;
  for (i = 1; i + 1 < argc; i++) {
    if (strcmp(argv[i], "--real-run-v1-test") == 0 &&
        strcmp(argv[i + 1], "1") == 0) {
      test_mode_seen = 1;
      break;
    }
  }
  if (!test_mode_seen ||
      !t64_phase17_test_expected_init(&expected)) {
    return 64;
  }
  if (mode == NULL) mode = "valid-nonpass";
  if (strcmp(mode, "wall-timeout") == 0) {
    if (write_pid_file() != 0) return 65;
    for (;;) pause();
  }
  if (strcmp(mode, "malformed") == 0) {
    (void)write_all(STDERR_FILENO, short_capture, sizeof short_capture - 1u);
    return write_all(STDOUT_FILENO, "{bad", 4u) == 0 ? 0 : 66;
  }
  if (strcmp(mode, "oversized") == 0) {
    memset(report, 'x', sizeof report);
    (void)write_all(STDERR_FILENO, short_capture, sizeof short_capture - 1u);
    return write_all(STDOUT_FILENO, report,
                     T64_REAL_RUN_V1_MAX_BYTES + 1u) == 0
               ? 0
               : 67;
  }
  memset(&child, 0, sizeof child);
  child.identity = expected.identity;
  child.guest_bound = expected.guest_bound;
  child.progress_known = true;
  child.guest_ticks = 1u;
  child.retired = 1u;
  child.guest.stop_kind = T64_REAL_RUN_V1_STOP_UNSUPPORTED;
  child.guest.first_failure.present = true;
  child.guest.first_failure.kind =
      T64_REAL_RUN_V1_FAILURE_UNSUPPORTED_EXECUTION;
  child.guest.first_failure.tick = 1u;
  if (strcmp(mode, "output-overflow") == 0) {
    memset(large_capture, 'O', sizeof large_capture);
    capture = large_capture;
    capture_length = sizeof large_capture;
    child.guest.stop_kind = T64_REAL_RUN_V1_STOP_OUTPUT_OVERFLOW;
  }
  if (strcmp(mode, "guest-bound") == 0) {
    /* A deterministic supervisor-level guest-tick timeout: the guest reaches
     * the test bound without completing, so the supervisor must classify it
     * timeout and never pass. Ticks and retirement equal the bound, and the
     * first failure names the guest-bound stop at the same tick. */
    child.guest_ticks = expected.guest_bound;
    child.retired = expected.guest_bound;
    child.guest.stop_kind = T64_REAL_RUN_V1_STOP_GUEST_BOUND;
    child.guest.first_failure.kind = T64_REAL_RUN_V1_FAILURE_GUEST_BOUND;
    child.guest.first_failure.tick = expected.guest_bound;
  }
  child.guest.log_bytes = (uint64_t)capture_length;
  set_sha(capture, capture_length, child.guest.log_sha256);
  if (strcmp(mode, "output-mismatch") == 0) {
    static const uint8_t different[] = "not the captured bytes\n";
    child.guest.log_bytes = sizeof different - 1u;
    set_sha(different, sizeof different - 1u, child.guest.log_sha256);
  }
  if (!t64_real_run_v1_write_child(&child, &expected, report, sizeof report,
                                  &report_length)) {
    return 68;
  }
  if (strcmp(mode, "truncated") == 0) report_length = 24u;
  (void)write_all(STDERR_FILENO, capture, capture_length);
  if (write_all(STDOUT_FILENO, report, report_length) != 0) return 69;
  if (strcmp(mode, "nonzero-exit") == 0) return 17;
  if (strcmp(mode, "signal-exit") == 0) {
    (void)signal(SIGTERM, SIG_DFL);
    (void)raise(SIGTERM);
    return 70;
  }
  return 0;
}
