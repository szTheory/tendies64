/*
 * VER-07 (Phase 14, plan 14-05): split versus whole advance, and export and import at cuts with the
 * unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest, running and
 * DMA in flight. The invariants, cut classes, partitions, drain rule, controls and mutant anchors are
 * those of docs/spec/state-microcode-cases.md, committed before this file existed. This file holds
 * no expectation taken from a run: every compared value comes from the whole run of the same build,
 * and the cut ticks it prints are regression pins.
 *
 * ROMs: T64_QTRACE_ROM (phase13-qtrace-s32k) and T64_QMIX_ROM (phase14-qmix-s32k) on the provisional
 * family id ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k. Public calls only for the run, digest,
 * export, import and packet copy; internal accessors (core/t64_internal.h) for the cut classes and
 * the drain rule only, read access.
 *
 * Cases (registered as unit.core.state.v27-microcode.<case>):
 *   split-qtrace, split-qmix       every partition equals the whole run
 *   import-qtrace, import-qmix     export at every cut, import into a fresh machine, equal to the
 *                                  whole run; re-export byte-equal to the blob
 *   doctored-blob                  one in-flight SP DMA field changed and re-signed: refused or a
 *                                  different final digest
 * Control modes (not registered; each must fail):
 *   require-class-b-qtrace         demands class (b) of the queue tracer ROM
 *   doctored-blob-undoctored       the doctored-blob case without the change
 *
 * usage: test_state_v27_microcode --case NAME
 */
#include "state_import_helpers.h"

#define FAMILY_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k"
#define V27_DOMAIN "t64.state.si.27"
#define RUN_BUDGET UINT64_C(100000000)
#define WINDOW_TICKS UINT64_C(64)
#define STALL_LIMIT 1000u
#define MAX_PACKETS 16u
#define MAX_DRAINS 16u
#define MAX_CUTS 8u
#define DRAIN_KEY_END UINT64_MAX
#define ROM_CAPACITY (1u << 20)

/* ---- the two ROMs and their compared RDRAM regions --------------------- */

typedef struct {
  uint32_t address;
  uint32_t bytes;
} region;

/* fixtures/qtrace/qtrace_layout.inc: QT_PHYS_DMA_OUT, QT_PHYS_RESULTS, QT_PHYS_QUEUE. */
static const region qtrace_regions[] = {
    {UINT32_C(0x00110000), 64u},
    {UINT32_C(0x00180000), 8192u},
    {UINT32_C(0x00200000), 4096u}};
/* fixtures/qmix/qmix_layout.inc: MX_PHYS_OUT0 to the end of the OUTU region, MX_PHYS_S1 to the end
 * of S3, MX_PHYS_RESULTS and the results block extent. */
static const region qmix_regions[] = {
    {UINT32_C(0x00110000), 0xA00u},
    {UINT32_C(0x00102000), 0x1000u},
    {UINT32_C(0x00180000), 0x500u}};

typedef struct {
  const char *name;
  const char *env;
  const region *regions;
  size_t region_count;
  bool mixer;
  uint8_t *rom;
  size_t rom_length;
} rom_spec;

static rom_spec qtrace_rom = {"qtrace", "T64_QTRACE_ROM", qtrace_regions,
                              sizeof qtrace_regions / sizeof qtrace_regions[0],
                              false, NULL, 0u};
static rom_spec qmix_rom = {"qmix", "T64_QMIX_ROM", qmix_regions,
                            sizeof qmix_regions / sizeof qmix_regions[0], true,
                            NULL, 0u};

static bool load_rom(rom_spec *rom) {
  const char *path = getenv(rom->env);
  FILE *file;
  size_t length;

  if (rom->rom != NULL) return true;
  if (path == NULL || path[0] == '\0') {
    fprintf(stderr, "%s is not set\n", rom->env);
    return false;
  }
  rom->rom = (uint8_t *)malloc(ROM_CAPACITY);
  if (rom->rom == NULL) return false;
  file = fopen(path, "rb");
  if (file == NULL) {
    fprintf(stderr, "cannot open the %s ROM\n", rom->name);
    return false;
  }
  length = fread(rom->rom, 1u, ROM_CAPACITY, file);
  if (ferror(file) != 0 || fgetc(file) != EOF || length == 0u) {
    (void)fclose(file);
    return false;
  }
  if (fclose(file) != 0) return false;
  rom->rom_length = length;
  return true;
}

static t64_machine *create_rom_machine(const rom_spec *rom) {
  const t64_profile_descriptor *profile = NULL;
  t64_machine *machine = NULL;

  T64_CHECK_INT(t64_profile_lookup(FAMILY_ID, &profile), T64_STATUS_OK);
  if (profile == NULL) return NULL;
  T64_CHECK_INT(t64_machine_create(
                    &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(
                        &allocator, profile),
                    &machine),
                T64_STATUS_OK);
  if (machine == NULL) return NULL;
  if (t64_machine_admit_rom(machine, rom->rom, rom->rom_length) != T64_STATUS_OK) {
    T64_CHECK(false);
    t64_machine_destroy(machine);
    return NULL;
  }
  return machine;
}

/* ---- packets and the drain rule ---------------------------------------- */

typedef struct {
  t64_audio_packet_info info;
  uint8_t *bytes;
  size_t copied;
} packet_rec;

typedef struct {
  uint64_t key;
  uint32_t count;
  uint64_t first_sequence;
} drain_rec;

typedef struct {
  packet_rec packets[MAX_PACKETS];
  size_t packet_count;
  drain_rec drains[MAX_DRAINS];
  size_t drain_count;
  bool overflow;
} capture;

static void capture_free(capture *cap) {
  size_t i;

  for (i = 0u; i < cap->packet_count; i++) free(cap->packets[i].bytes);
  (void)memset(cap, 0, sizeof *cap);
}

/* Copies every retained packet; one drain record with the given key. */
static bool drain_all(t64_machine *machine, capture *cap, uint64_t key) {
  drain_rec *d;

  if (cap->drain_count >= MAX_DRAINS) {
    cap->overflow = true;
    return false;
  }
  d = &cap->drains[cap->drain_count++];
  d->key = key;
  d->count = 0u;
  d->first_sequence = 0u;
  for (;;) {
    t64_audio_packet_info info = T64_AUDIO_PACKET_INFO_INIT;
    packet_rec *p;

    if (t64_audio_info(machine, &info) != T64_STATUS_OK) break;
    if (cap->packet_count >= MAX_PACKETS || info.byte_length == 0u ||
        info.byte_length > T64_AUDIO_MAX_PACKET_BYTES) {
      cap->overflow = true;
      return false;
    }
    p = &cap->packets[cap->packet_count];
    p->info = info;
    p->bytes = (uint8_t *)malloc((size_t)info.byte_length);
    if (p->bytes == NULL) return false;
    p->copied = 0u;
    if (t64_audio_copy(machine, p->bytes, (size_t)info.byte_length,
                       &p->copied) != T64_STATUS_OK) {
      free(p->bytes);
      p->bytes = NULL;
      return false;
    }
    if (d->count == 0u) d->first_sequence = info.sequence;
    d->count++;
    cap->packet_count++;
  }
  return true;
}

/* The backpressure stop: the front scheduler event is the AI sample event waiting for packet room. */
static bool front_waits_for_audio(const t64_machine *machine, uint64_t *tick_out) {
  const t64_event *front;

  if (machine->queue_count == 0u) return false;
  front = &machine->events[machine->queue_head % T64_EVENT_QUEUE_CAPACITY];
  if (!t64_ai_event_waits_for_output_capacity(machine, front)) return false;
  *tick_out = front->tick;
  return true;
}

typedef enum { STOP_FAILED = 0, STOP_AT_BOUND, STOP_DONE } stop_kind;

/* Advances to `bound` under the drain rule: a BOUND stop at the bound, or the completion. */
static stop_kind advance_bound(t64_machine *machine, uint64_t bound, capture *cap) {
  unsigned idle = 0u;
  uint64_t last_tick = machine->tick;

  for (;;) {
    t64_stop_request request = T64_STOP_REQUEST_INIT(T64_STOP_GUEST_TICK, bound);
    t64_stop_result result = T64_STOP_RESULT_INIT;
    const t64_status status = t64_machine_advance(machine, &request, &result);
    uint64_t key = 0u;

    if (status != T64_STATUS_OK) {
      fprintf(stderr, "advance failed: status %u at tick %llu\n", (unsigned)status,
              (unsigned long long)machine->tick);
      return STOP_FAILED;
    }
    if (result.reason == T64_STOP_REASON_BOUND) return STOP_AT_BOUND;
    if (result.reason == T64_STOP_REASON_GUEST_COMPLETION) return STOP_DONE;
    if (result.reason != T64_STOP_REASON_RESOURCE_LIMIT) {
      fprintf(stderr, "unexpected stop reason %u at tick %llu\n",
              (unsigned)result.reason, (unsigned long long)machine->tick);
      return STOP_FAILED;
    }
    if (front_waits_for_audio(machine, &key)) {
      if (!drain_all(machine, cap, key)) return STOP_FAILED;
      idle = 0u;
      continue;
    }
    if (machine->tick == last_tick) {
      if (++idle > STALL_LIMIT) {
        fprintf(stderr, "stalled at tick %llu\n", (unsigned long long)machine->tick);
        return STOP_FAILED;
      }
    } else {
      idle = 0u;
      last_tick = machine->tick;
    }
  }
}

/* ---- cut classes ------------------------------------------------------- */

typedef struct {
  bool a;
  bool b;
  bool b2;
  bool c;
} classes;

static bool ai_sample_event_pending(const t64_machine *machine) {
  size_t i;

  for (i = 0u; i < machine->queue_count; i++) {
    const t64_event *event =
        &machine->events[(machine->queue_head + i) % T64_EVENT_QUEUE_CAPACITY];

    if (event->device == T64_AI_DEVICE && event->kind == T64_AI_EVENT_SAMPLE &&
        event->token == machine->ai.event_token) {
      return true;
    }
  }
  return false;
}

static classes classes_of(const t64_machine *machine) {
  classes k;
  const bool running = (machine->rsp.sp_status & T64_RSP_STATUS_HALT) == 0u;

  k.a = machine->sp.active.valid && machine->tick < machine->sp.active.end_tick &&
        running;
  k.b2 = machine->ai.active && machine->ai.descriptor_count == 2u;
  k.b = machine->ai.active &&
        (machine->ai.descriptor_count == 2u || ai_sample_event_pending(machine));
  k.c = (machine->mi_pending & T64_MI_INTERRUPT_AI) != 0u;
  return k;
}

typedef struct {
  uint64_t tick;
  bool b2;
} cut;

/* Asserts the classes the ROM requires at a cut (on any machine stopped there). */
static void check_cut_classes(const rom_spec *rom, const t64_machine *machine,
                              const cut *at, const char *label) {
  const classes k = classes_of(machine);

  T64_CHECK_INT(machine->tick, at->tick);
  T64_CHECK(k.a);
  if (rom->mixer) {
    T64_CHECK(k.b);
    T64_CHECK(k.c);
    if (at->b2) T64_CHECK(k.b2);
  }
  if (!k.a || (rom->mixer && (!k.b || !k.c || (at->b2 && !k.b2)))) {
    fprintf(stderr, "%s: cut %llu lost its class (a=%d b=%d b2=%d c=%d)\n", label,
            (unsigned long long)at->tick, (int)k.a, (int)k.b, (int)k.b2, (int)k.c);
  }
}

typedef struct {
  uint64_t *ticks;
  size_t count;
  size_t capacity;
} tick_set;

static void set_add(tick_set *s, uint64_t tick) {
  if (s->count == s->capacity) {
    const size_t grown = s->capacity == 0u ? 4096u : s->capacity * 2u;
    uint64_t *more = (uint64_t *)realloc(s->ticks, grown * sizeof *more);

    if (more == NULL) {
      T64_CHECK(false);
      return;
    }
    s->ticks = more;
    s->capacity = grown;
  }
  s->ticks[s->count++] = tick;
}

typedef struct {
  tick_set a, b, c, q, ab, m1, m2;
} observation;

static void observation_free(observation *o) {
  free(o->a.ticks);
  free(o->b.ticks);
  free(o->c.ticks);
  free(o->q.ticks);
  free(o->ab.ticks);
  free(o->m1.ticks);
  free(o->m2.ticks);
  (void)memset(o, 0, sizeof *o);
}

static void print_set(const char *rom, const char *name, const tick_set *s) {
  if (s->count == 0u) {
    printf("regression pin (provisional id): %s class %s ticks 0\n", rom, name);
    return;
  }
  printf("regression pin (provisional id): %s class %s ticks %zu first %llu last %llu\n",
         rom, name, s->count, (unsigned long long)s->ticks[0],
         (unsigned long long)s->ticks[s->count - 1u]);
}

/* ---- one run, its outcome and the comparison --------------------------- */

typedef struct {
  bool completed;
  uint64_t completion_tick;
  uint8_t digest[T64_DIGEST_SIZE];
  uint8_t *regions;
  size_t region_bytes;
  uint32_t sp_status;
  uint32_t rsp_pc;
  uint32_t ai_status;
  capture cap;
} outcome;

static void outcome_free(outcome *o) {
  free(o->regions);
  capture_free(&o->cap);
  (void)memset(o, 0, sizeof *o);
}

/* After the completion stop: the end drain, then every compared value. */
static bool finish_run(const rom_spec *rom, t64_machine *machine, outcome *out) {
  size_t i;
  size_t total = 0u;
  size_t at = 0u;

  out->completed = true;
  out->completion_tick = machine->tick;
  if (!drain_all(machine, &out->cap, DRAIN_KEY_END)) return false;
  if (!digest_of(machine, out->digest)) return false;
  for (i = 0u; i < rom->region_count; i++) total += rom->regions[i].bytes;
  out->regions = (uint8_t *)malloc(total);
  if (out->regions == NULL) return false;
  for (i = 0u; i < rom->region_count; i++) {
    const region *r = &rom->regions[i];

    if ((size_t)r->address + r->bytes > machine->profile.rdram_bytes) return false;
    (void)memcpy(out->regions + at, machine->ram + r->address, r->bytes);
    at += r->bytes;
  }
  out->region_bytes = total;
  out->sp_status = machine->rsp.sp_status;
  out->rsp_pc = machine->rsp.pc;
  T64_CHECK_INT(t64_ai_read_register(machine, UINT32_C(0x0450000C), &out->ai_status),
                T64_STATUS_OK);
  return true;
}

static void print_digest(const char *label, const uint8_t digest[T64_DIGEST_SIZE]) {
  size_t i;

  fprintf(stderr, "%s ", label);
  for (i = 0u; i < T64_DIGEST_SIZE; i++) fprintf(stderr, "%02x", digest[i]);
  fprintf(stderr, "\n");
}

static bool packets_equal(const packet_rec *x, const packet_rec *y) {
  const t64_audio_packet_info *p = &x->info;
  const t64_audio_packet_info *q = &y->info;

  return p->sequence == q->sequence && p->first_sample_index == q->first_sample_index &&
         p->first_tick == q->first_tick && p->last_tick == q->last_tick &&
         p->frame_count == q->frame_count && p->rate_numerator == q->rate_numerator &&
         p->rate_denominator == q->rate_denominator && p->channels == q->channels &&
         p->bits_per_sample == q->bits_per_sample && p->encoding == q->encoding &&
         p->byte_length == q->byte_length && x->copied == y->copied &&
         x->copied == (size_t)p->byte_length &&
         memcmp(x->bytes, y->bytes, x->copied) == 0;
}

/* Every compared value of the document; the first difference is printed with its label. */
static void compare_outcome(const char *label, const outcome *got, const outcome *want) {
  size_t i;
  bool same;

  T64_CHECK(got->completed);
  T64_CHECK(!got->cap.overflow);
  T64_CHECK_INT(got->completion_tick, want->completion_tick);
  same = memcmp(got->digest, want->digest, sizeof got->digest) == 0;
  T64_CHECK(same);
  if (!same) {
    fprintf(stderr, "%s: final digest differs\n", label);
    print_digest("  got ", got->digest);
    print_digest("  want", want->digest);
  }
  T64_CHECK_INT(got->cap.packet_count, want->cap.packet_count);
  for (i = 0u; i < got->cap.packet_count && i < want->cap.packet_count; i++) {
    same = packets_equal(&got->cap.packets[i], &want->cap.packets[i]);
    T64_CHECK(same);
    if (!same) fprintf(stderr, "%s: packet %zu differs\n", label, i);
  }
  T64_CHECK_INT(got->cap.drain_count, want->cap.drain_count);
  for (i = 0u; i < got->cap.drain_count && i < want->cap.drain_count; i++) {
    const drain_rec *g = &got->cap.drains[i];
    const drain_rec *w = &want->cap.drains[i];

    same = g->key == w->key && g->count == w->count &&
           g->first_sequence == w->first_sequence;
    T64_CHECK(same);
    if (!same) {
      fprintf(stderr, "%s: drain %zu differs (key %llu count %u, want key %llu count %u)\n",
              label, i, (unsigned long long)g->key, (unsigned)g->count,
              (unsigned long long)w->key, (unsigned)w->count);
    }
  }
  same = got->region_bytes == want->region_bytes &&
         memcmp(got->regions, want->regions, got->region_bytes) == 0;
  T64_CHECK(same);
  if (!same) fprintf(stderr, "%s: RDRAM output bytes differ\n", label);
  T64_CHECK_INT(got->sp_status, want->sp_status);
  T64_CHECK_INT(got->rsp_pc, want->rsp_pc);
  T64_CHECK_INT(got->ai_status, want->ai_status);
  if (got->completion_tick != want->completion_tick) {
    fprintf(stderr, "%s: completion tick %llu, whole run %llu\n", label,
            (unsigned long long)got->completion_tick,
            (unsigned long long)want->completion_tick);
  }
}

typedef enum { PART_WHOLE = 0, PART_STEP, PART_WINDOW } part_kind;

typedef struct {
  part_kind kind;
  uint64_t step;
  const cut *at;
} partition;

/* Runs the ROM from admission to completion under one partition. With `obs`, the one-tick pass
 * records the class sets of every tick. */
static bool run_partition(const rom_spec *rom, const partition *p, outcome *out,
                          observation *obs) {
  t64_machine *machine = create_rom_machine(rom);
  stop_kind stop = STOP_AT_BOUND;
  bool ok = false;

  (void)memset(out, 0, sizeof *out);
  if (machine == NULL) return false;
  if (p->kind == PART_WHOLE) {
    stop = advance_bound(machine, RUN_BUDGET, &out->cap);
  } else if (p->kind == PART_STEP) {
    while (stop == STOP_AT_BOUND && machine->tick < RUN_BUDGET) {
      stop = advance_bound(machine, machine->tick + p->step, &out->cap);
      if (stop == STOP_AT_BOUND && obs != NULL) {
        const classes k = classes_of(machine);
        const uint64_t t = machine->tick;

        if (k.a) set_add(&obs->a, t);
        if (k.b) set_add(&obs->b, t);
        if (k.c) set_add(&obs->c, t);
        if (k.a) set_add(&obs->q, t);
        if (k.a && k.b) set_add(&obs->ab, t);
        if (k.a && k.b && k.c) set_add(&obs->m1, t);
        if (k.a && k.b2 && k.c) set_add(&obs->m2, t);
      }
    }
  } else {
    const uint64_t start = p->at->tick > WINDOW_TICKS ? p->at->tick - WINDOW_TICKS : 0u;

    stop = advance_bound(machine, start, &out->cap);
    while (stop == STOP_AT_BOUND && machine->tick < p->at->tick + WINDOW_TICKS) {
      stop = advance_bound(machine, machine->tick + 1u, &out->cap);
      if (stop == STOP_AT_BOUND && machine->tick == p->at->tick) {
        check_cut_classes(rom, machine, p->at, "window");
      }
    }
    if (stop == STOP_AT_BOUND) stop = advance_bound(machine, RUN_BUDGET, &out->cap);
  }
  if (stop == STOP_DONE) {
    ok = finish_run(rom, machine, out);
  } else {
    fprintf(stderr, "%s: the run did not complete (stop %d at tick %llu)\n", rom->name,
            (int)stop, (unsigned long long)machine->tick);
  }
  t64_machine_destroy(machine);
  T64_CHECK(ok);
  return ok;
}

/* ---- cut selection ----------------------------------------------------- */

static size_t add_cuts(cut *cuts, size_t count, const tick_set *s, bool b2) {
  const size_t picks[3] = {0u, s->count / 2u, s->count - 1u};
  size_t i;
  size_t j;

  for (i = 0u; i < 3u && s->count > 0u; i++) {
    const uint64_t tick = s->ticks[picks[i]];
    bool seen = false;

    for (j = 0u; j < count; j++) {
      if (cuts[j].tick == tick) {
        cuts[j].b2 = cuts[j].b2 || b2;
        seen = true;
      }
    }
    if (!seen && count < MAX_CUTS) {
      cuts[count].tick = tick;
      cuts[count].b2 = b2;
      count++;
    }
  }
  return count;
}

static int compare_cut(const void *left, const void *right) {
  const uint64_t x = ((const cut *)left)->tick;
  const uint64_t y = ((const cut *)right)->tick;

  return x < y ? -1 : (x > y ? 1 : 0);
}

/* The observation pass (also the one-tick partition) and the cuts of the document. Returns the
 * cut count; 0 when a required class is never offered (the test then fails). */
static size_t observe(const rom_spec *rom, bool require_b, outcome *one_tick,
                      cut cuts[MAX_CUTS]) {
  observation obs;
  const partition p = {PART_STEP, 1u, NULL};
  size_t count = 0u;
  size_t i;
  bool missing = false;

  (void)memset(&obs, 0, sizeof obs);
  if (!run_partition(rom, &p, one_tick, &obs)) {
    observation_free(&obs);
    return 0u;
  }
  print_set(rom->name, "a", &obs.a);
  print_set(rom->name, "b", &obs.b);
  print_set(rom->name, "c", &obs.c);
  if (rom->mixer) {
    print_set(rom->name, "a+b+c", &obs.m1);
    print_set(rom->name, "a+b2+c", &obs.m2);
  }
  if (obs.a.count == 0u) {
    printf("no cut offers class a\n");
    missing = true;
  }
  if ((rom->mixer || require_b) && obs.b.count == 0u) {
    printf("no cut offers class b\n");
    missing = true;
  }
  if (rom->mixer && obs.c.count == 0u) {
    printf("no cut offers class c\n");
    missing = true;
  }
  if (!rom->mixer && require_b && !missing && obs.ab.count == 0u) {
    printf("no cut offers class a and b together\n");
    missing = true;
  }
  if (rom->mixer && !missing && obs.m1.count == 0u) {
    printf("no cut offers class a, b and c together\n");
    missing = true;
  }
  if (rom->mixer && !missing && obs.m2.count == 0u) {
    printf("no cut offers class b with descriptor count 2 together with a and c\n");
    missing = true;
  }
  T64_CHECK(!missing);
  if (!missing) {
    if (rom->mixer) {
      count = add_cuts(cuts, count, &obs.m1, false);
      count = add_cuts(cuts, count, &obs.m2, true);
    } else if (require_b) {
      /* the control: a cut must hold (a) and (b); the qtrace ROM never starts AI */
      count = add_cuts(cuts, count, &obs.ab, false);
    } else {
      count = add_cuts(cuts, count, &obs.q, false);
    }
    qsort(cuts, count, sizeof cuts[0], compare_cut);
    T64_CHECK(count >= 3u);
    for (i = 0u; i < count; i++) {
      printf("regression pin (provisional id): %s cut %zu tick %llu%s\n", rom->name, i,
             (unsigned long long)cuts[i].tick, cuts[i].b2 ? " (descriptor count 2)" : "");
    }
  }
  observation_free(&obs);
  return count;
}

/* ---- cases ------------------------------------------------------------- */

static void case_split(rom_spec *rom) {
  outcome whole;
  outcome one_tick;
  cut cuts[MAX_CUTS];
  size_t count;
  size_t i;
  static const uint64_t steps[3] = {7u, 997u, 65537u};
  const partition whole_p = {PART_WHOLE, 0u, NULL};

  (void)memset(&whole, 0, sizeof whole);
  if (!load_rom(rom)) {
    T64_CHECK(false);
    return;
  }
  count = observe(rom, false, &one_tick, cuts);
  if (count == 0u || !run_partition(rom, &whole_p, &whole, NULL)) {
    outcome_free(&one_tick);
    outcome_free(&whole);
    return;
  }
  printf("regression pin (provisional id): %s completion tick %llu, packets %zu, drains %zu\n",
         rom->name, (unsigned long long)whole.completion_tick, whole.cap.packet_count,
         whole.cap.drain_count);
  compare_outcome("one-tick", &one_tick, &whole);
  outcome_free(&one_tick);
  for (i = 0u; i < 3u; i++) {
    const partition p = {PART_STEP, steps[i], NULL};
    outcome got;
    char label[64];

    (void)snprintf(label, sizeof label, "step %llu", (unsigned long long)steps[i]);
    if (run_partition(rom, &p, &got, NULL)) compare_outcome(label, &got, &whole);
    outcome_free(&got);
  }
  for (i = 0u; i < count; i++) {
    const partition p = {PART_WINDOW, 0u, &cuts[i]};
    outcome got;
    char label[64];

    (void)snprintf(label, sizeof label, "window %llu",
                   (unsigned long long)cuts[i].tick);
    if (run_partition(rom, &p, &got, NULL)) compare_outcome(label, &got, &whole);
    outcome_free(&got);
  }
  printf("%s: whole, one-tick, steps 7, 997, 65537 and %zu windows compared\n",
         rom->name, count);
  outcome_free(&whole);
}

/* A fresh machine advanced to the cut under the drain rule (drains go to `cap`). */
static t64_machine *machine_at_cut(const rom_spec *rom, const cut *at, capture *cap) {
  t64_machine *machine = create_rom_machine(rom);

  if (machine == NULL) return NULL;
  if (advance_bound(machine, at->tick, cap) != STOP_AT_BOUND ||
      machine->tick != at->tick) {
    fprintf(stderr, "%s: did not reach cut %llu\n", rom->name,
            (unsigned long long)at->tick);
    T64_CHECK(false);
    t64_machine_destroy(machine);
    return NULL;
  }
  return machine;
}

static t64_machine *import_into_fresh(const rom_spec *rom, const uint8_t *blob,
                                      size_t length, t64_status *status_out,
                                      t64_state_import_report *report) {
  t64_machine *peer = create_rom_machine(rom);

  if (peer == NULL) return NULL;
  poison_import_report(report);
  *status_out = t64_machine_state_import(peer, blob, length, 0u, report);
  return peer;
}

static void import_one(const rom_spec *rom, const cut *at, const outcome *whole) {
  outcome got;
  t64_machine *source;
  t64_machine *peer;
  t64_state_import_report report = T64_STATE_IMPORT_REPORT_INIT;
  t64_status status = T64_STATUS_OK;
  uint8_t *blob;
  uint8_t *again;
  size_t length = 0u;
  size_t again_length = 0u;
  char label[64];

  (void)memset(&got, 0, sizeof got);
  (void)snprintf(label, sizeof label, "import at %llu", (unsigned long long)at->tick);
  source = machine_at_cut(rom, at, &got.cap);
  if (source == NULL) return;
  check_cut_classes(rom, source, at, "source");
  blob = export_blob(source, &length);
  if (blob == NULL) {
    t64_machine_destroy(source);
    capture_free(&got.cap);
    return;
  }
  peer = import_into_fresh(rom, blob, length, &status, &report);
  T64_CHECK_INT(status, T64_STATUS_OK);
  T64_CHECK_INT(report.reason, T64_STATE_REASON_NONE);
  if (status != T64_STATUS_OK) {
    fprintf(stderr, "%s: import refused: status %u reason %u section %u rule %u\n", label,
            (unsigned)status, (unsigned)report.reason, (unsigned)report.section_id,
            (unsigned)report.rule);
  }
  if (peer != NULL && status == T64_STATUS_OK) {
    check_cut_classes(rom, peer, at, "imported");
    T64_CHECK(digests_equal(source, peer));
    again = export_blob(peer, &again_length);
    T64_CHECK(again != NULL && again_length == length &&
              memcmp(again, blob, length) == 0);
    if (again == NULL || again_length != length || memcmp(again, blob, length) != 0) {
      fprintf(stderr, "%s: the re-export differs from the blob\n", label);
    }
    free(again);
    if (advance_bound(peer, RUN_BUDGET, &got.cap) == STOP_DONE &&
        finish_run(rom, peer, &got)) {
      compare_outcome(label, &got, whole);
    } else {
      fprintf(stderr, "%s: the imported run did not complete\n", label);
      T64_CHECK(false);
    }
  }
  if (peer != NULL) t64_machine_destroy(peer);
  t64_machine_destroy(source);
  free(blob);
  outcome_free(&got);
}

static void case_import(rom_spec *rom) {
  outcome whole;
  outcome one_tick;
  cut cuts[MAX_CUTS];
  size_t count;
  size_t i;
  const partition whole_p = {PART_WHOLE, 0u, NULL};

  (void)memset(&whole, 0, sizeof whole);
  if (!load_rom(rom)) {
    T64_CHECK(false);
    return;
  }
  count = observe(rom, false, &one_tick, cuts);
  outcome_free(&one_tick);
  if (count == 0u || !run_partition(rom, &whole_p, &whole, NULL)) {
    outcome_free(&whole);
    return;
  }
  for (i = 0u; i < count; i++) import_one(rom, &cuts[i], &whole);
  printf("%s: %zu cuts exported, imported and compared\n", rom->name, count);
  outcome_free(&whole);
}

/* ---- the doctored blob -------------------------------------------------- */

/* The re-signing helper of core/tests/test_state_v27.c (domain text of the blob), written from the
 * container definition, never by calling a production helper. */
static void resign_domain(uint8_t *blob, size_t length, unsigned flags,
                          const char *domain) {
  const uint32_t count = rd32(blob + 0x018u);
  uint32_t i;

  if (length < D_TABLE + D_TRAILER_BYTES || count > 32u) return;
  if ((flags & RS_SECTIONS) != 0u) {
    for (i = 0u; i < count; i++) {
      uint8_t *entry = blob + D_TABLE + (size_t)D_ENTRY * i;
      const uint64_t offset = rd64(entry + E_OFF);
      const uint64_t body = rd64(entry + E_LEN);

      if (offset <= length && body <= length - offset) {
        sha_of(blob + offset, (size_t)body, entry + E_HASH);
      }
    }
  }
  if ((flags & RS_DECLARED) != 0u) {
    t64_sha256_ctx context;
    uint8_t digest[T64_DIGEST_SIZE];

    t64_sha256_init(&context);
    t64_sha256_update(&context, (const uint8_t *)domain, D_DOMAIN_BYTES);
    for (i = 0u; i < count; i++) {
      const uint8_t *entry = blob + D_TABLE + (size_t)D_ENTRY * i;
      const uint32_t id = rd32(entry + E_ID);
      const uint64_t offset = rd64(entry + E_OFF);
      const uint64_t body = rd64(entry + E_LEN);
      uint8_t marker[4];

      if (id == 16u) continue;
      put32(marker, id);
      t64_sha256_update(&context, marker, sizeof marker);
      if (offset <= length && body <= length - offset) {
        t64_sha256_update(&context, blob + offset, (size_t)body);
      }
    }
    t64_sha256_final(&context, digest);
    (void)memcpy(blob + 0x070u, digest, sizeof digest);
  }
  if ((flags & RS_TRAILER) != 0u) {
    sha_of(blob, length - D_TRAILER_BYTES, blob + length - D_TRAILER_BYTES);
  }
}

static bool find_section(const uint8_t *blob, uint32_t id, size_t *offset,
                         size_t *length) {
  const uint32_t count = rd32(blob + 0x018u);
  uint32_t i;

  for (i = 0u; i < count && i < 32u; i++) {
    const uint8_t *entry = blob + D_TABLE + (size_t)D_ENTRY * i;

    if (rd32(entry + E_ID) == id) {
      *offset = (size_t)rd64(entry + E_OFF);
      *length = (size_t)rd64(entry + E_LEN);
      return true;
    }
  }
  return false;
}

/* The offset of the unique big-endian triple (beat cursor, setup remaining, active DMA token) of the
 * machine in the warm-device section, or 0 when it is absent or not unique. */
static size_t locate_beat_cursor(const uint8_t *blob, size_t length,
                                 const t64_machine *machine) {
  uint8_t triple[24];
  size_t base = 0u;
  size_t body = 0u;
  size_t found = 0u;
  size_t hits = 0u;
  size_t i;

  put64(triple, machine->rsp.dma_beat_cursor);
  put64(triple + 8u, machine->rsp.dma_setup_remaining);
  put64(triple + 16u, machine->rsp.active_dma_token);
  if (!find_section(blob, T64_STATE_SECTION_WARM_DEVICES, &base, &body) ||
      base > length || body > length - base || body < sizeof triple) {
    return 0u;
  }
  for (i = 0u; i + sizeof triple <= body; i++) {
    if (memcmp(blob + base + i, triple, sizeof triple) == 0) {
      found = base + i;
      hits++;
    }
  }
  T64_CHECK_INT(hits, 1u);
  return hits == 1u ? found : 0u;
}

static void case_doctored(bool doctor) {
  rom_spec *rom = &qmix_rom;
  outcome whole;
  outcome one_tick;
  cut cuts[MAX_CUTS];
  size_t count;
  size_t i;
  const partition whole_p = {PART_WHOLE, 0u, NULL};
  t64_machine *source = NULL;
  capture cap;
  uint8_t *blob = NULL;
  size_t length = 0u;
  const cut *chosen = NULL;

  (void)memset(&whole, 0, sizeof whole);
  (void)memset(&cap, 0, sizeof cap);
  if (!load_rom(rom)) {
    T64_CHECK(false);
    return;
  }
  count = observe(rom, false, &one_tick, cuts);
  outcome_free(&one_tick);
  if (count == 0u || !run_partition(rom, &whole_p, &whole, NULL)) {
    outcome_free(&whole);
    return;
  }
  for (i = 0u; i < count && chosen == NULL; i++) {
    capture_free(&cap);
    source = machine_at_cut(rom, &cuts[i], &cap);
    if (source == NULL) break;
    if (source->sp.active.valid &&
        source->rsp.dma_beat_cursor + UINT64_C(16) <=
            (uint64_t)source->sp.active.payload_bytes) {
      chosen = &cuts[i];
    } else {
      t64_machine_destroy(source);
      source = NULL;
    }
  }
  T64_CHECK(chosen != NULL);
  if (chosen == NULL) {
    printf("no mixer cut has two beats left\n");
    capture_free(&cap);
    outcome_free(&whole);
    return;
  }
  check_cut_classes(rom, source, chosen, "doctored source");
  printf("regression pin (provisional id): doctored cut %llu, beat cursor %llu of %u bytes\n",
         (unsigned long long)chosen->tick,
         (unsigned long long)source->rsp.dma_beat_cursor,
         (unsigned)source->sp.active.payload_bytes);
  blob = export_blob(source, &length);
  if (blob != NULL) {
    uint8_t *copy = (uint8_t *)malloc(length);
    size_t at = locate_beat_cursor(blob, length, source);
    t64_state_import_report report = T64_STATE_IMPORT_REPORT_INIT;
    t64_status status = T64_STATUS_OK;
    t64_machine *peer;

    T64_CHECK(copy != NULL);
    T64_CHECK(at != 0u);
    if (copy != NULL && at != 0u) {
      /* the exporter's integrity fields equal a re-signing from the container definition */
      (void)memcpy(copy, blob, length);
      resign_domain(copy, length, RS_ALL, V27_DOMAIN);
      T64_CHECK(memcmp(copy, blob, length) == 0);
      if (doctor) put64(copy + at, rd64(copy + at) + UINT64_C(8));
      resign_domain(copy, length, RS_ALL, V27_DOMAIN);
      peer = import_into_fresh(rom, copy, length, &status, &report);
      if (status != T64_STATUS_OK) {
        printf("doctored blob refused: status %u reason %u section %u rule %u\n",
               (unsigned)status, (unsigned)report.reason, (unsigned)report.section_id,
               (unsigned)report.rule);
        T64_CHECK(true);
      } else if (peer != NULL) {
        outcome got;
        bool differs;

        (void)memset(&got, 0, sizeof got);
        got.cap = cap;
        (void)memset(&cap, 0, sizeof cap);
        if (advance_bound(peer, RUN_BUDGET, &got.cap) == STOP_DONE &&
            finish_run(rom, peer, &got)) {
          differs = memcmp(got.digest, whole.digest, sizeof got.digest) != 0;
          print_digest("doctored final digest", got.digest);
          print_digest("whole-run final digest", whole.digest);
          printf("doctored blob accepted; final digest %s the whole run's\n",
                 differs ? "differs from" : "equals");
          T64_CHECK(differs);
        } else {
          printf("doctored blob accepted; the run did not complete\n");
        }
        outcome_free(&got);
      }
      if (peer != NULL) t64_machine_destroy(peer);
    }
    free(copy);
    free(blob);
  }
  t64_machine_destroy(source);
  capture_free(&cap);
  outcome_free(&whole);
}

/* ---- the class control -------------------------------------------------- */

static void case_require_class_b_qtrace(void) {
  outcome one_tick;
  cut cuts[MAX_CUTS];

  if (!load_rom(&qtrace_rom)) {
    T64_CHECK(false);
    return;
  }
  (void)observe(&qtrace_rom, true, &one_tick, cuts);
  outcome_free(&one_tick);
}

int main(int argc, char **argv) {
  static const char *const cases[] = {"split-qtrace", "split-qmix", "import-qtrace",
                                      "import-qmix", "doctored-blob"};
  int status;

  if (argc == 2 && strcmp(argv[1], "--list-cases") == 0) {
    size_t index;

    for (index = 0u; index < sizeof cases / sizeof cases[0]; index++) {
      printf("%s\n", cases[index]);
    }
    return 0;
  }
  if (argc != 3 || strcmp(argv[1], "--case") != 0) {
    fprintf(stderr, "usage: %s [--list-cases|--case NAME]\n", argv[0]);
    return 2;
  }
  if (strcmp(argv[2], "split-qtrace") == 0) {
    case_split(&qtrace_rom);
    status = T64_TEST_FINISH("unit.core.state.v27-microcode.split-qtrace");
  } else if (strcmp(argv[2], "split-qmix") == 0) {
    case_split(&qmix_rom);
    status = T64_TEST_FINISH("unit.core.state.v27-microcode.split-qmix");
  } else if (strcmp(argv[2], "import-qtrace") == 0) {
    case_import(&qtrace_rom);
    status = T64_TEST_FINISH("unit.core.state.v27-microcode.import-qtrace");
  } else if (strcmp(argv[2], "import-qmix") == 0) {
    case_import(&qmix_rom);
    status = T64_TEST_FINISH("unit.core.state.v27-microcode.import-qmix");
  } else if (strcmp(argv[2], "doctored-blob") == 0) {
    case_doctored(true);
    status = T64_TEST_FINISH("unit.core.state.v27-microcode.doctored-blob");
  } else if (strcmp(argv[2], "require-class-b-qtrace") == 0) {
    case_require_class_b_qtrace();
    status = T64_TEST_FINISH("control.require-class-b-qtrace");
  } else if (strcmp(argv[2], "doctored-blob-undoctored") == 0) {
    case_doctored(false);
    status = T64_TEST_FINISH("control.doctored-blob-undoctored");
  } else {
    fprintf(stderr, "unknown case: %s\n", argv[2]);
    return 2;
  }
  free(qtrace_rom.rom);
  free(qmix_rom.rom);
  return status;
}
