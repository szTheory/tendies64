# Authored constants and data of the Phase 14 mixer resampling variants (AUD-04, plan 14-07).
# Included by fixtures/qmix/qmix.S only when the assembler symbol QMIX_VARIANTS is defined (the
# variant ROM phase14-qmix-variants-s32k); the base ROMs never see this file. Parsed by
# fixtures/qmix/qmix_variants.py, which imports fixtures/qmix/qmix_model.py unchanged, so the guest
# and the variant expectation cannot disagree about an address, a step or a sample.
# Every value here is authored by this repository; none is copied from any upstream file.
#
# Allowed lines: "# comment", ".equ NAME, VALUE" (a literal or a sum of literals and earlier names
# of this file), ".pushsection .rodata", ".popsection", ".balign 8", labels, ".hword" and ".byte"
# lists. The volume table, the patched filter state, the global volume, the RDRAM map of the guest
# image, the output regions, the settings block addresses and the results block are the base ones
# (fixtures/qmix/qmix_layout.inc and fixtures/qmix/qmix_waves.inc, unchanged).
#
# Sets (docs/spec/audio-mixer-variants.md): four commands, each on its own settings block, each
# rendering 40 frames into one of the four base output buffers, all four played through AI.
# Channel slot 0 is 16-bit (volume table entry 0: left 0x6000, right 0x8000) and slot 1 is 8-bit
# (entry 1: left 0x6000, right 0, hard panned left), so the small mixer core runs every command.
#   V05   step 0.5:  16-bit 0x1000, 8-bit 0x0800   (settings S1, output OUT0)
#   V20   step 2.0:  16-bit 0x4000, 8-bit 0x2000   (settings S2, output OUT1)
#   V125  step 1.25: 16-bit 0x2800, 8-bit 0x1400   (settings S2U, output OUT2)
#   VLP   looping:   16-bit step 0x2000, length 24 bytes, loop 16 bytes;
#                    8-bit step 0x2000, length 20 bytes, loop 12 bytes (settings S3, output OUT3)
# A looping waveform's data is its length in bytes followed by 64 authored continuation bytes, byte
# (length + i) = byte (length - loop + (i mod loop)), because the mixer reads its 64-byte window as it
# is and applies the loop only when the position leaves the window. Every waveform is 8-aligned and
# followed by at least 64 zero bytes (the guest zero-fills each stride first).

# ---- results block variant word (R_VARIANT of the layout) ----
.equ MV_VARIANT_ID,         2

# ---- variant waveforms: slot s of command v at MV_PHYS_WAVES + (2 * v + s) * MV_WAVE_STRIDE ----
.equ MV_PHYS_WAVES,         0x00106000
.equ MV_WAVE_STRIDE,        0x100
.equ MV_WAVE_COUNT,         8
.equ MV_CMD_COUNT,          4
.equ MV_SLOTS,              2
.equ MV_FRAMES,             40
.equ MV_STEP16_HALF,        0x1000
.equ MV_STEP8_HALF,         0x0800
.equ MV_STEP16_DOUBLE,      0x4000
.equ MV_STEP8_DOUBLE,       0x2000
.equ MV_STEP16_5_4,         0x2800
.equ MV_STEP8_5_4,          0x1400

# V05, step 0.5 (20 samples each: 40 frames * 0.5)
.equ MV_V0_S0_WAVE,         0x00106000
.equ MV_V0_S0_BYTES,        40
.equ MV_V0_S0_FLAGS,        4
.equ MV_V0_S0_STEP,         0x1000
.equ MV_V0_S0_LEN,          0x00028000
.equ MV_V0_S0_LOOP,         0
.equ MV_V0_S1_WAVE,         0x00106100
.equ MV_V0_S1_BYTES,        20
.equ MV_V0_S1_FLAGS,        0
.equ MV_V0_S1_STEP,         0x0800
.equ MV_V0_S1_LEN,          0x00014000
.equ MV_V0_S1_LOOP,         0

# V20, step 2.0 (80 samples each: 40 frames * 2)
.equ MV_V1_S0_WAVE,         0x00106200
.equ MV_V1_S0_BYTES,        160
.equ MV_V1_S0_FLAGS,        4
.equ MV_V1_S0_STEP,         0x4000
.equ MV_V1_S0_LEN,          0x000A0000
.equ MV_V1_S0_LOOP,         0
.equ MV_V1_S1_WAVE,         0x00106300
.equ MV_V1_S1_BYTES,        80
.equ MV_V1_S1_FLAGS,        0
.equ MV_V1_S1_STEP,         0x2000
.equ MV_V1_S1_LEN,          0x00050000
.equ MV_V1_S1_LOOP,         0

# V125, step 1.25 (50 samples for 40 frames; the 8-bit data is 52 bytes, a word multiple)
.equ MV_V2_S0_WAVE,         0x00106400
.equ MV_V2_S0_BYTES,        100
.equ MV_V2_S0_FLAGS,        4
.equ MV_V2_S0_STEP,         0x2800
.equ MV_V2_S0_LEN,          0x00064000
.equ MV_V2_S0_LOOP,         0
.equ MV_V2_S1_WAVE,         0x00106500
.equ MV_V2_S1_BYTES,        52
.equ MV_V2_S1_FLAGS,        0
.equ MV_V2_S1_STEP,         0x1400
.equ MV_V2_S1_LEN,          0x00034000
.equ MV_V2_S1_LOOP,         0

# VLP, looping (BYTES = length + 64 continuation bytes)
.equ MV_V3_S0_WAVE,         0x00106600
.equ MV_V3_S0_BYTES,        88
.equ MV_V3_S0_FLAGS,        4
.equ MV_V3_S0_STEP,         0x2000
.equ MV_V3_S0_LEN,          0x00018000
.equ MV_V3_S0_LOOP,         0x00010000
.equ MV_V3_S1_WAVE,         0x00106700
.equ MV_V3_S1_BYTES,        84
.equ MV_V3_S1_FLAGS,        0
.equ MV_V3_S1_STEP,         0x2000
.equ MV_V3_S1_LEN,          0x00014000
.equ MV_V3_S1_LOOP,         0x0000C000

# ---- the four commands in guest order (word 0, word 1, output, settings) ----
.equ MV_CMD0_W0,            0x10008000
.equ MV_CMD0_W1,            0x00280002
.equ MV_CMD0_OUT,           0x00110000
.equ MV_CMD0_SETTINGS,      0x00102000
.equ MV_CMD1_W0,            0x10008000
.equ MV_CMD1_W1,            0x00280002
.equ MV_CMD1_OUT,           0x00110200
.equ MV_CMD1_SETTINGS,      0x00102400
.equ MV_CMD2_W0,            0x10008000
.equ MV_CMD2_W1,            0x00280002
.equ MV_CMD2_OUT,           0x00110400
.equ MV_CMD2_SETTINGS,      0x00102800
.equ MV_CMD3_W0,            0x10008000
.equ MV_CMD3_W1,            0x00280002
.equ MV_CMD3_OUT,           0x00110600
.equ MV_CMD3_SETTINGS,      0x00102C00

# ---- waveform data (anchor samples are named in docs/spec/audio-mixer-variants.md) ----
        .pushsection .rodata
        .balign 8
mv_v0_s0:
        .hword 8192, 3, -3, 23584, 23851, 14395, 7431, 14121
        .hword -4858, -29572, 5329, 12577, -24275, 1718, -10334, 29310
        .hword -16751, 13011, -20268, 17376
        .balign 8
mv_v0_s1:
        .byte  0x40, 0x00, 0x00, 0x98, 0x71, 0xD0, 0xBA, 0x1D
        .byte  0xBE, 0x4A, 0x98, 0x0F, 0x9A, 0xAC, 0xBD, 0x8D
        .byte  0xAF, 0x85, 0xA7, 0xAE
        .balign 8
mv_v1_s0:
        .hword 8192, -29999, 3, -24070, -28185, -28326, -10602, -27336
        .hword -22101, -19916, -23964, 28786, 13369, 1351, 18969, 9910
        .hword -11846, 27396, -28947, 19490, 14723, -10310, 1049, -15893
        .hword 28237, -2671, 26219, -21179, -17691, -272, 15556, -303
        .hword -17904, 10075, 4888, 11636, 483, -6804, -10440, -16312
        .hword 22464, -21771, -17069, 24320, 12966, -2950, 5299, 8641
        .hword 15289, -14531, 5752, -8169, -20509, -1665, 1990, -19452
        .hword -4082, -17152, 25228, -21530, 24267, -5989, 11922, -18205
        .hword -13819, 506, 3747, -19176, 10517, -20525, -11951, 26754
        .hword 3960, 4270, -19180, -23188, 5858, 4661, 29536, 27368
        .balign 8
mv_v1_s1:
        .byte  0x40, 0x7F, 0x00, 0x8D, 0x75, 0x43, 0x57, 0x3B
        .byte  0x0F, 0x32, 0xBF, 0x31, 0xF8, 0x68, 0x66, 0xDD
        .byte  0xF6, 0xA6, 0x45, 0x0D, 0xC8, 0x94, 0x8F, 0x69
        .byte  0x89, 0xBD, 0x07, 0xA6, 0xFB, 0x7E, 0x6D, 0xAB
        .byte  0xD5, 0xDC, 0x94, 0x5A, 0xB7, 0x15, 0xAA, 0x5E
        .byte  0xF1, 0xEF, 0x4B, 0x02, 0xFE, 0x1C, 0xC4, 0xAD
        .byte  0x4B, 0x3F, 0x6E, 0xD7, 0x3C, 0x48, 0x64, 0xCA
        .byte  0xD2, 0x91, 0xB9, 0xB3, 0x0A, 0xF7, 0x76, 0x6E
        .byte  0x88, 0xF9, 0x77, 0xBC, 0x79, 0x78, 0x37, 0x41
        .byte  0xFD, 0x31, 0x08, 0xC5, 0x27, 0x75, 0x7D, 0x0D
        .balign 8
mv_v2_s0:
        .hword 26604, -2490, -27928, 29306, 9824, -4738, -24382, -5425
        .hword 17119, -24879, -9719, 2957, -25258, 21004, -9946, 2295
        .hword -28933, -27139, 18387, 23581, 22529, -3777, 6917, 14255
        .hword -21181, 6264, 20327, 23098, 27719, 16554, 19814, 16643
        .hword 8192, -19112, -1196, -24836, -19972, -6729, 23523, -27041
        .hword 18592, -20866, 28106, -13988, 17354, 23518, 2688, 29675
        .hword 16487, 27818
        .balign 8
mv_v2_s1:
        .byte  0xAA, 0xFF, 0xF5, 0xBF, 0x6E, 0x58, 0x5C, 0x46
        .byte  0x89, 0x34, 0x2C, 0x06, 0xA1, 0xEE, 0xF0, 0x32
        .byte  0xB4, 0x7C, 0x17, 0x4C, 0xBF, 0x95, 0x62, 0x83
        .byte  0x12, 0x93, 0xBC, 0x05, 0xAF, 0x4B, 0xFF, 0x6F
        .byte  0xC0, 0x60, 0xE1, 0x0F, 0xF3, 0x94, 0xB6, 0xAD
        .byte  0xE3, 0xB7, 0xF8, 0x80, 0x3A, 0x21, 0x42, 0xB2
        .byte  0x96, 0x42, 0x8F, 0x80
# VLP 16-bit: samples 0 to 11, then 32 continuation samples (samples 4 to 11 repeated four times)
        .balign 8
mv_v3_s0:
        .hword 26987, 11588, 6054, -28950, 32767, 22250, 2421, 11937
        .hword 6491, -18403, 6353, -1282, 32767, 22250, 2421, 11937
        .hword 6491, -18403, 6353, -1282, 32767, 22250, 2421, 11937
        .hword 6491, -18403, 6353, -1282, 32767, 22250, 2421, 11937
        .hword 6491, -18403, 6353, -1282, 32767, 22250, 2421, 11937
        .hword 6491, -18403, 6353, -1282
# VLP 8-bit: bytes 0 to 19, then 64 continuation bytes (bytes 8 to 19 repeated)
        .balign 8
mv_v3_s1:
        .byte  0x62, 0x3B, 0x42, 0x50, 0xF0, 0x84, 0x51, 0x40
        .byte  0x04, 0x1F, 0xC8, 0x52, 0x40, 0xCF, 0x77, 0x62
        .byte  0x94, 0xF4, 0xB0, 0x28, 0x04, 0x1F, 0xC8, 0x52
        .byte  0x40, 0xCF, 0x77, 0x62, 0x94, 0xF4, 0xB0, 0x28
        .byte  0x04, 0x1F, 0xC8, 0x52, 0x40, 0xCF, 0x77, 0x62
        .byte  0x94, 0xF4, 0xB0, 0x28, 0x04, 0x1F, 0xC8, 0x52
        .byte  0x40, 0xCF, 0x77, 0x62, 0x94, 0xF4, 0xB0, 0x28
        .byte  0x04, 0x1F, 0xC8, 0x52, 0x40, 0xCF, 0x77, 0x62
        .byte  0x94, 0xF4, 0xB0, 0x28, 0x04, 0x1F, 0xC8, 0x52
        .byte  0x40, 0xCF, 0x77, 0x62, 0x94, 0xF4, 0xB0, 0x28
        .byte  0x04, 0x1F, 0xC8, 0x52
        .popsection
