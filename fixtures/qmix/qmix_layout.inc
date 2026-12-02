# Authored constants of the Phase 14 mixer guest (fixtures/qmix/qmix.S) and of the
# independent model (fixtures/qmix/qmix_model.py), which parses this file, so the guest
# and the expectation cannot disagree about an address, a size or a register value.
# Assembler include: only "# comment" lines and ".equ NAME, VALUE" lines, where VALUE is
# a literal or a sum of literals and earlier names. Nothing here is copied from any
# upstream file; the pinned offsets below are numbers that the builder cross-checks
# against nm of the pinned build (it fails when one differs).

# ---- CPU-visible hardware addresses (KSEG1, uncached) ----
.equ MX_UNCACHED,           0xA0000000
.equ MX_SP_REGS,            0xA4040000
.equ MX_SP_PC_REG,          0xA4080000
.equ MX_SP_DMEM,            0xA4000000
.equ MX_MI_INTR,            0xA4300008
.equ MX_AI_REGS,            0xA4500000
.equ MX_MI_AI_BIT,          0x00000004
.equ MX_AI_STATUS_MASK,     0xC0000000
.equ MX_AI_FULL_BIT,        0x80000000
.equ MX_AI_BUSY_BIT,        0x40000000

# ---- SP_STATUS write words (the Phase 13 protocol constants, docs/spec/rsp-queue-tracer.md) ----
.equ MX_ST_HALT_RSP,        0x00000002
.equ MX_ST_SETUP,           0x00D2AA00
.equ MX_ST_START,           0x00000005
.equ MX_ST_FLUSH,           0x01000005
.equ MX_ST_CLEAR_SYNC,      0x00002008

# ---- queue words: the Phase 13 syncpoint pair and the mixer command ----
.equ MX_CMD_TWS_SYNC,       0x08004010
.equ MX_CMD_TWS_MASK,       0x00000200
.equ MX_CMD_MIX_BASE,       0x10000000
.equ MX_BATCH_BYTES,        24

# ---- pinned kernel offsets (nm of the pinned queue kernel; cross-checked by the builder) ----
.equ MX_SYM_WAKEUP,         0x018
.equ MX_DMEM_OVERLAY_TABLE, 0x008
.equ MX_DMEM_OVERLAY_IDMAP, 0x048
.equ MX_DMEM_RDRAM_PTR,     0x0E0
.equ MX_DMEM_CURRENT_OVL,   0x0E4
.equ MX_IMAGE_TABLE_ID1,    0x004
.equ MX_IMAGE_IDMAP,        0x040
.equ MX_IMAGE_IDMAP_WORD,   0x00010000

# ---- pinned mixer offsets (nm of the pinned mixer build; cross-checked by the builder) ----
.equ MX_DMEM_OVL_DATA,      0x200
.equ MX_DMEM_DATA_END,      0x2E0
.equ MX_IMEM_OVL_TEXT,      0x288
.equ MX_IMEM_TEXT_END,      0xD20
.equ MX_DMEM_XVOL_L,        0x250
.equ MX_DMEM_XVOL_R,        0x290
.equ MX_DMEM_SETTINGS,      0x2F0
.equ MX_DMEM_SETTINGS_END,  0x670

# ---- segment sizes (bytes), as pinned by repo.ucode-qualify and research R-ENTRY ----
.equ MX_KERNEL_TEXT_BYTES,  648
.equ MX_KERNEL_DATA_BYTES,  512
.equ MX_MIXER_TEXT_BYTES,   3360
.equ MX_MIXER_DATA_BYTES,   736
.equ MX_OVL_TEXT_BYTES,     2712
.equ MX_OVL_DATA_BYTES,     224
.equ MX_SETTINGS_BYTES,     896
.equ MX_XVOL_BYTES,         128
.equ MX_XVOL_OFFSET,        0x50
.equ MX_SAMPLE_WINDOW,      64

# ---- overlay registration (table entry for id 1, header patch) ----
.equ MX_OVL_DATA_TOP,       13
.equ MX_OVL_TEXT_LEN_M1,    2711
.equ MX_OVL_CMD_BASE,       0x20
.equ MX_OVL_HEADER_W3,      0x0A970020

# ---- RDRAM map (physical addresses) ----
.equ MX_PHYS_TEXT,          0x00100000
.equ MX_PHYS_DATA,          0x00100400
.equ MX_PHYS_STATE,         0x00100800
.equ MX_PHYS_HEADER,        0x00100900
.equ MX_PHYS_DUMMY,         0x00100910
.equ MX_PHYS_OVL_DATA,      0x00100A00
.equ MX_PHYS_XVOL_SAVE,     0x00100B00
.equ MX_PHYS_OVL_TEXT,      0x00101000
.equ MX_PHYS_S1,            0x00102000
.equ MX_PHYS_S2,            0x00102400
.equ MX_PHYS_S2U,           0x00102800
.equ MX_PHYS_S3,            0x00102C00
.equ MX_PHYS_WAVES,         0x00104000
.equ MX_WAVE_STRIDE,        0x100
.equ MX_PHYS_OUT0,          0x00110000
.equ MX_PHYS_OUT1,          0x00110200
.equ MX_PHYS_OUT2,          0x00110400
.equ MX_PHYS_OUT3,          0x00110600
.equ MX_PHYS_OUTU_REGION,   0x00110800
.equ MX_PHYS_OUTU,          0x00110804
.equ MX_OUT_REGION_BYTES,   0x100
.equ MX_PHYS_RESULTS,       0x00180000
.equ MX_PHYS_QUEUE,         0x00200000
.equ MX_PHYS_HIGHQ,         0x00280000
.equ MX_PHYS_RDPBUF0,       0x00300000
.equ MX_PHYS_RDPBUF1,       0x00310000
.equ MX_RDPBUF_SIZE,        0x00010000

# ---- authored fill words of the output regions and the 8-byte neighbor pattern of OUTU ----
.equ MX_OUT_FILL,           0xC3C3C3C3
.equ MX_NEIGHBOR_BEFORE,    0x5AA55AA5
.equ MX_NEIGHBOR_AFTER,     0xA55AA55A

# ---- sizes (words unless named) ----
.equ MX_TEXT_WORDS,         162
.equ MX_DATA_WORDS,         128
.equ MX_STATE_WORDS,        56
.equ MX_OVL_DATA_WORDS,     56
.equ MX_OVL_TEXT_WORDS,     678
.equ MX_RESULTS_WORDS,      512
.equ MX_QUEUE_WORDS,        512
.equ MX_HIGHQ_WORDS,        64
.equ MX_TEXT_LEN_M1,        647
.equ MX_DATA_LEN_M1,        511
.equ MX_STATE_LEN_M1,       223
.equ MX_HEADER_LEN_M1,      15

# ---- the render: 40 frames per command, 160 bytes of 16-bit stereo ----
.equ MX_FRAMES,             40
.equ MX_BUF_BYTES,          160
.equ MX_GLOBAL_VOLUME,      0x8000
.equ MX_STEP16,             0x2000
.equ MX_STEP8,              0x1000
.equ MX_FLAGS16,            4
.equ MX_FLAGS8,             0

# ---- AI register values (docs/spec/audio-interface.md: DACRATE + 1 >= 66 * (BITRATE + 1)) ----
.equ MX_DACRATE,            4223
.equ MX_BITRATE,            15
.equ MX_AI_CLOCK_HZ,        48681812
.equ MX_TICKS_PER_SECOND,   62500000
.equ MX_CMD_BUDGET_TICKS,   50000

# ---- waveforms: channel c at MX_PHYS_WAVES + c * MX_WAVE_STRIDE, zero padded to the stride ----
.equ MX_WAVE_COUNT,         9
.equ MX_CH0_WAVE,           0x00104000
.equ MX_CH0_BYTES,          160
.equ MX_CH0_FLAGS,          4
.equ MX_CH0_STEP,           0x2000
.equ MX_CH0_LEN,            0x000A0000
.equ MX_CH1_WAVE,           0x00104100
.equ MX_CH1_BYTES,          80
.equ MX_CH1_FLAGS,          0
.equ MX_CH1_STEP,           0x1000
.equ MX_CH1_LEN,            0x00050000
.equ MX_CH2_WAVE,           0x00104200
.equ MX_CH2_BYTES,          160
.equ MX_CH2_FLAGS,          4
.equ MX_CH2_STEP,           0x2000
.equ MX_CH2_LEN,            0x000A0000
.equ MX_CH3_WAVE,           0x00104300
.equ MX_CH3_BYTES,          80
.equ MX_CH3_FLAGS,          4
.equ MX_CH3_STEP,           0x2000
.equ MX_CH3_LEN,            0x00050000
.equ MX_CH4_WAVE,           0x00104400
.equ MX_CH4_BYTES,          40
.equ MX_CH4_FLAGS,          0
.equ MX_CH4_STEP,           0x1000
.equ MX_CH4_LEN,            0x00028000
.equ MX_CH5_WAVE,           0x00104500
.equ MX_CH5_BYTES,          80
.equ MX_CH5_FLAGS,          4
.equ MX_CH5_STEP,           0x2000
.equ MX_CH5_LEN,            0x00050000
.equ MX_CH6_WAVE,           0x00104600
.equ MX_CH6_BYTES,          40
.equ MX_CH6_FLAGS,          0
.equ MX_CH6_STEP,           0x1000
.equ MX_CH6_LEN,            0x00028000
.equ MX_CH7_WAVE,           0x00104700
.equ MX_CH7_BYTES,          80
.equ MX_CH7_FLAGS,          4
.equ MX_CH7_STEP,           0x2000
.equ MX_CH7_LEN,            0x00050000
.equ MX_CH8_WAVE,           0x00104800
.equ MX_CH8_BYTES,          80
.equ MX_CH8_FLAGS,          4
.equ MX_CH8_STEP,           0x2000
.equ MX_CH8_LEN,            0x00050000

# ---- settings blocks: records written for channels 0 .. RECORDS-1, positions 0, no loop ----
.equ MX_S1_RECORDS,         1
.equ MX_S2_RECORDS,         3
.equ MX_S2U_RECORDS,        3
.equ MX_S3_RECORDS,         9
.equ MX_RECORD_BYTES,       24
.equ MX_RECORDS_OFFSET,     128

# ---- the five commands in guest order (word 0, word 1, output, settings) ----
.equ MX_CMD_COUNT,          5
.equ MX_CMD0_W0,            0x10008000
.equ MX_CMD0_W1,            0x00280001
.equ MX_CMD0_OUT,           0x00110000
.equ MX_CMD0_SETTINGS,      0x00102000
.equ MX_CMD1_W0,            0x10008000
.equ MX_CMD1_W1,            0x00280003
.equ MX_CMD1_OUT,           0x00110200
.equ MX_CMD1_SETTINGS,      0x00102400
.equ MX_CMD2_W0,            0x10008000
.equ MX_CMD2_W1,            0x00280003
.equ MX_CMD2_OUT,           0x00110400
.equ MX_CMD2_SETTINGS,      0x00102400
.equ MX_CMD3_W0,            0x10008000
.equ MX_CMD3_W1,            0x00280009
.equ MX_CMD3_OUT,           0x00110600
.equ MX_CMD3_SETTINGS,      0x00102C00
.equ MX_CMD4_W0,            0x10008000
.equ MX_CMD4_W1,            0x00280003
.equ MX_CMD4_OUT,           0x00110804
.equ MX_CMD4_SETTINGS,      0x00102800

# ---- results block (byte offsets from MX_PHYS_RESULTS, big-endian words) ----
.equ R_VARIANT,             0x000
.equ R_TIMEOUT,             0x004
.equ R_BOOT_STATUS,         0x010
.equ R_BOOT_PC,             0x014
.equ R_DONE,                0x0F0
.equ R_CMD_BASE,            0x100
.equ R_CMD_STRIDE,          0x040
.equ R_CMD_STATUS,          0x000
.equ R_CMD_PC,              0x004
.equ R_CMD_STATUS_AFTER,    0x008
.equ R_CMD_POS,             0x010
.equ R_AI_BASE,             0x300
.equ R_AI_STRIDE,           0x008
.equ R_AI_COUNT,            11
.equ R_XVOL,                0x400
.equ MX_DONE_MAGIC,         0x514D4958
.equ MX_VARIANT_MAIN,       0
.equ MX_VARIANT_WRONG,      1

# ---- timeout markers written to R_TIMEOUT (the wait that ran out; 0 means none) ----
.equ MX_TO_BOOT_HALT,       1
.equ MX_TO_BOOT_DMA,        2
.equ MX_TO_BOOT_IDLE,       3
.equ MX_TO_SYNC,            16
.equ MX_TO_IDLE,            32
.equ MX_TO_AI_NOT_FULL,     48
.equ MX_TO_AI_IDLE,         64
