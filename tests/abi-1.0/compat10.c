/*
 * ABI 1.0 header consumer (Phase 13, plan 13-08, API-08).
 *
 * This file includes ONLY the frozen copy of the 1.0 public header under
 * tests/abi-1.0/include and is compiled with plain cc against the installed
 * archive of whatever library minor is current. It shows that a consumer built
 * from the 1.0 header still creates, runs and is refused correctly.
 *
 * Macros the check passes (scripts/check-install.sh abi10):
 *   T64_COMPAT_LIBRARY_VERSION   the ABI version the INSTALLED header states
 *   T64_COMPAT_LIBRARY_MINOR     its minor
 *   T64_COMPAT_FINAL_DIGEST_HEX  the composite final-state digest pin of
 *                                tests/installed-consumer/t64c_composite.h
 *                                (a runner-recorded pin, not independent)
 * The compiled header version and the installed version are never compared for
 * equality: the first is 1.0 by assertion, the second is what the installed
 * header says.
 *
 *   compat10 ROM_PATH
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <tendies64/t64_machine.h>

#ifndef T64_COMPAT_LIBRARY_VERSION
#error "T64_COMPAT_LIBRARY_VERSION is passed by the check"
#endif
#ifndef T64_COMPAT_LIBRARY_MINOR
#error "T64_COMPAT_LIBRARY_MINOR is passed by the check"
#endif
#ifndef T64_COMPAT_FINAL_DIGEST_HEX
#error "T64_COMPAT_FINAL_DIGEST_HEX is passed by the check"
#endif

/* Compile-time: the header this file sees is the frozen 1.0 header. */
typedef char t64_compat10_header_is_abi_1_0
    [(T64_ABI_VERSION == UINT32_C(0x00010000)) ? 1 : -1];

#define COMPAT_PROFILE "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k"
#define COMPAT_NEW_PROFILE "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k"
#define COMPAT_BOUND UINT64_C(600000)
#define COMPAT_SLICE UINT64_C(4096)
#define COMPAT_MAX_ROM (64u * 1024u * 1024u)

static unsigned long compat_checks = 0ul;
static unsigned long compat_failures = 0ul;

static void compat_check(bool ok, const char *what) {
  compat_checks++;
  if (!ok) {
    compat_failures++;
  }
  (void)printf("compat10: %s: %s\n", what, ok ? "ok" : "FAILED");
}

/* Host allocator: malloc with the alignment kept by hand; the raw pointer is
 * stored just before the aligned block. */
static bool compat_allocate(void *context, size_t size, size_t alignment,
                            t64_host_storage *storage_out) {
  uintptr_t aligned;
  unsigned char *raw;

  (void)context;
  if (storage_out == NULL || size == 0u || alignment == 0u ||
      (alignment & (alignment - 1u)) != 0u) {
    return false;
  }
  raw = (unsigned char *)malloc(size + alignment + sizeof(void *));
  if (raw == NULL) {
    return false;
  }
  aligned = ((uintptr_t)raw + sizeof(void *) + alignment - 1u) &
            ~((uintptr_t)alignment - 1u);
  memcpy((void *)(aligned - sizeof(void *)), &raw, sizeof raw);
  storage_out->data = (void *)aligned;
  storage_out->capacity = size;
  storage_out->alignment = alignment;
  return true;
}

static void compat_release(void *context, t64_host_storage storage) {
  unsigned char *raw;

  (void)context;
  if (storage.data == NULL) {
    return;
  }
  memcpy(&raw, (unsigned char *)storage.data - sizeof(void *), sizeof raw);
  free(raw);
}

static uint8_t *compat_read_file(const char *path, size_t *length_out) {
  FILE *file = fopen(path, "rb");
  long size;
  uint8_t *bytes;

  if (file == NULL) {
    return NULL;
  }
  if (fseek(file, 0, SEEK_END) != 0 || (size = ftell(file)) <= 0 ||
      (unsigned long)size > COMPAT_MAX_ROM || fseek(file, 0, SEEK_SET) != 0) {
    (void)fclose(file);
    return NULL;
  }
  bytes = (uint8_t *)malloc((size_t)size);
  if (bytes == NULL || fread(bytes, 1u, (size_t)size, file) != (size_t)size) {
    free(bytes);
    (void)fclose(file);
    return NULL;
  }
  (void)fclose(file);
  *length_out = (size_t)size;
  return bytes;
}

/* Drain both packet rings and the text prefix so a RESOURCE_LIMIT stop is
 * resumable (the pattern of the installed consumer's composite case). */
static bool compat_drain(t64_machine *machine, size_t *text_length) {
  static uint8_t text[512];
  uint8_t packet[64];

  for (;;) {
    t64_video_packet_info info = T64_VIDEO_PACKET_INFO_INIT;
    size_t copied = 0u;
    t64_status status = t64_video_info(machine, &info);

    if (status == T64_STATUS_NOT_READY) {
      break;
    }
    if (status != T64_STATUS_OK || info.packet_bytes > sizeof packet ||
        t64_video_copy(machine, packet, sizeof packet, &copied) != T64_STATUS_OK) {
      return false;
    }
  }
  for (;;) {
    t64_audio_packet_info info = T64_AUDIO_PACKET_INFO_INIT;
    size_t copied = 0u;
    t64_status status = t64_audio_info(machine, &info);

    if (status == T64_STATUS_NOT_READY) {
      break;
    }
    if (status != T64_STATUS_OK || info.byte_length > sizeof packet ||
        t64_audio_copy(machine, packet, sizeof packet, &copied) != T64_STATUS_OK) {
      return false;
    }
  }
  {
    t64_output_drain_result result = T64_OUTPUT_DRAIN_RESULT_INIT;
    t64_status status = t64_machine_output_drain(
        machine, text + *text_length, sizeof text - *text_length, &result);

    if (status != T64_STATUS_OK ||
        result.copied_bytes > sizeof text - *text_length) {
      return false;
    }
    *text_length += (size_t)result.copied_bytes;
  }
  return true;
}

/* Run the composite ROM with its two input events to guest completion. */
static bool compat_run_composite(t64_machine *machine, const uint8_t *rom,
                                 size_t rom_length, char hex[65]) {
  static const char digits[] = "0123456789abcdef";
  uint8_t digest[T64_DIGEST_SIZE];
  size_t text_length = 0u;
  uint64_t tick = 0u;
  unsigned i;

  if (t64_machine_admit_rom(machine, rom, rom_length) != T64_STATUS_OK) {
    return false;
  }
  /* The input events of fixtures/composite (see t64c_composite.h). */
  if (t64_machine_queue_input(machine, UINT64_C(564000), 0u, 2049u, 20, -20) !=
          T64_STATUS_OK ||
      t64_machine_queue_input(machine, UINT64_C(582000), 0u, 17424u, -100,
                              100) != T64_STATUS_OK) {
    return false;
  }
  while (tick < COMPAT_BOUND) {
    const uint64_t target =
        COMPAT_BOUND - tick > COMPAT_SLICE ? tick + COMPAT_SLICE : COMPAT_BOUND;
    unsigned consecutive = 0u;
    uint32_t reason;

    for (;;) {
      t64_stop_result stop = T64_STOP_RESULT_INIT;
      t64_status status = t64_machine_advance(
          machine,
          &(t64_stop_request)T64_STOP_REQUEST_INIT(T64_STOP_GUEST_TICK, target),
          &stop);

      if (status != T64_STATUS_OK || stop.tick < tick || stop.tick > target ||
          !compat_drain(machine, &text_length)) {
        return false;
      }
      tick = stop.tick;
      reason = stop.reason;
      if (reason != T64_STOP_REASON_RESOURCE_LIMIT) {
        break;
      }
      if (++consecutive > 64u) {
        return false;
      }
    }
    if (reason == T64_STOP_REASON_GUEST_COMPLETION) {
      if (t64_machine_digest(machine, digest) != T64_STATUS_OK) {
        return false;
      }
      for (i = 0u; i < T64_DIGEST_SIZE; i++) {
        hex[2u * i] = digits[digest[i] >> 4];
        hex[2u * i + 1u] = digits[digest[i] & 15u];
      }
      hex[64] = '\0';
      return true;
    }
    if (reason != T64_STOP_REASON_BOUND) {
      return false;
    }
  }
  return false;
}

int main(int argc, char **argv) {
  const t64_host_allocator allocator =
      T64_HOST_ALLOCATOR_INIT(compat_allocate, compat_release, NULL);
  const t64_profile_descriptor *profile = NULL;
  t64_machine_create_info info =
      T64_MACHINE_CREATE_INFO_INIT(&allocator, NULL);
  t64_machine *machine = NULL;
  t64_status status;
  uint8_t *rom;
  size_t rom_length = 0u;
  char hex[65];

  if (argc != 2) {
    (void)fprintf(stderr, "usage: compat10 ROM_PATH\n");
    return 2;
  }
  rom = compat_read_file(argv[1], &rom_length);
  if (rom == NULL) {
    (void)fprintf(stderr, "compat10: cannot read the ROM\n");
    return 2;
  }

  compat_check(sizeof(t64_compat10_header_is_abi_1_0) == 1u,
               "compile-time: the header is ABI 1.0");
  compat_check(t64_abi_version() == (uint32_t)T64_COMPAT_LIBRARY_VERSION,
               "runtime: the library version is the installed header's version");

  status = t64_profile_lookup(COMPAT_PROFILE, &profile);
  compat_check(status == T64_STATUS_OK && profile != NULL,
               "lookup of the si-v2 s32k id");
  info = (t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(&allocator, profile);
  status = t64_machine_create(&info, &machine);
  compat_check(status == T64_STATUS_OK && machine != NULL,
               "create requesting ABI 1.0 is accepted");
  if (machine != NULL) {
    bool ran = compat_run_composite(machine, rom, rom_length, hex);

    compat_check(ran, "composite ROM runs to guest completion");
    compat_check(ran && strcmp(hex, T64_COMPAT_FINAL_DIGEST_HEX) == 0,
                 "composite final digest equals the pin (runner-recorded pin, not independent)");
    t64_machine_destroy(machine);
    machine = NULL;
  }

  info = (t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(&allocator, profile);
  info.abi_version = (uint32_t)T64_COMPAT_LIBRARY_VERSION + 1u;
  status = t64_machine_create(&info, &machine);
  compat_check(status == T64_STATUS_ABI_MISMATCH && machine == NULL,
               "create requesting the next ABI minor is refused with ABI_MISMATCH");
  if (machine != NULL) {
    t64_machine_destroy(machine);
    machine = NULL;
  }

#if T64_COMPAT_LIBRARY_MINOR >= 1
  profile = NULL;
  status = t64_profile_lookup(COMPAT_NEW_PROFILE, &profile);
  compat_check(status == T64_STATUS_OK && profile != NULL,
               "lookup of the new id by string at library minor 1");
  info = (t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(&allocator, profile);
  status = t64_machine_create(&info, &machine);
  compat_check(status == T64_STATUS_OK && machine != NULL,
               "create of the new id with the 1.0 header at library minor 1");
  if (machine != NULL) {
    t64_machine_destroy(machine);
  }
#endif

  free(rom);
  (void)printf("compat10: checks=%lu failures=%lu\n", compat_checks,
               compat_failures);
  if (compat_failures != 0ul) {
    (void)printf("compat10 FAIL\n");
    return 1;
  }
  (void)printf("compat10 PASS\n");
  return 0;
}
