# Authored constants of the Phase 15 rdpq guest (fixtures/qrdpq/qrdpq.S) and of the independent
# checker (fixtures/qrdpq/qrdpq_checker.py), which parses this file, so the guest and the expectation
# cannot disagree about an address, a command word or a size.
# Assembler include: only "# comment" lines and ".equ NAME, VALUE" lines, where VALUE is a literal or
# a sum or difference of literals and earlier names. Nothing here is copied from any upstream file:
# the pinned offsets and sizes are numbers that the builder cross-checks against nm and the built
# segments of the pinned build (it fails when one differs); every other value is authored here.

# ---- CPU-visible hardware addresses (KSEG1, uncached) ----
.equ QR_UNCACHED,               0xA0000000
.equ QR_SP_REGS,                0xA4040000
.equ QR_SP_PC_REG,              0xA4080000
.equ QR_SP_DMEM,                0xA4000000
.equ QR_DPC_REGS,               0xA4100000
.equ QR_MI_MODE,                0xA4300000
.equ QR_MI_INTR,                0xA4300008
.equ QR_MI_DP_BIT,              0x00000020
.equ QR_MI_CLEAR_DP,            0x00000800

# ---- SP_STATUS write words (the Phase 13 protocol constants, docs/spec/rsp-queue-tracer.md) ----
.equ QR_ST_HALT_RSP,            0x00000002
.equ QR_ST_SETUP,               0x00D2AA00
.equ QR_ST_START,               0x00000005
.equ QR_ST_FLUSH,               0x01000005
.equ QR_ST_CLEAR_SYNC,          0x00002008
.equ QR_ST_CLEAR_SIG1,          0x00000800
.equ QR_SP_SIGNAL_MASK,         0x00000300

# ---- queue words: the Phase 13 syncpoint pair ----
.equ QR_CMD_TWS_SYNC,           0x08004010
.equ QR_CMD_TWS_MASK,           0x00000200

# ---- pinned kernel offsets (nm of the pinned queue kernel; cross-checked by the builder) ----
.equ QR_SYM_WAKEUP,             0x018
.equ QR_DMEM_OVERLAY_TABLE,     0x008
.equ QR_DMEM_OVERLAY_IDMAP,     0x048
.equ QR_DMEM_RDPQ_OTHER_MODES,  0x0B8
.equ QR_DMEM_RDPQ_SCISSOR_RECT, 0x0C0
.equ QR_DMEM_RDPQ_DYN_BUFFERS,  0x0C8
.equ QR_DMEM_RDPQ_CURRENT,      0x0D0
.equ QR_DMEM_RDPQ_SENTINEL,     0x0D4
.equ QR_DMEM_RDPQ_FILL_COLOR,   0x0D8
.equ QR_DMEM_RDPQ_BITDEPTH,     0x0DC
.equ QR_DMEM_RDPQ_ONGOING,      0x0DD
.equ QR_DMEM_RDRAM_PTR,         0x0E0
.equ QR_DMEM_CURRENT_OVL,       0x0E4

# ---- state image offsets (image offset = DMEM offset - 0x008; the image covers DMEM 0x008..0x0E7) ----
.equ QR_IMAGE_BASE,             0x008
.equ QR_IMAGE_DUMMY,            0x000
.equ QR_IMAGE_TABLE_ID1,        0x004
.equ QR_IMAGE_IDMAP_CF,         0x04C
.equ QR_IMAGE_IDMAP_CF_WORD,    0x01010101
.equ QR_IMAGE_LOWPRI,           0x070
.equ QR_IMAGE_HIGHPRI,          0x074
.equ QR_IMAGE_DYN0,             0x0C0
.equ QR_IMAGE_DYN1,             0x0C4
.equ QR_IMAGE_CURRENT,          0x0C8
.equ QR_IMAGE_SENTINEL,         0x0CC
.equ QR_IMAGE_RDRAM_PTR,        0x0D8

# ---- the kernel data's initial scissor cache (pinned queue data; cross-checked by the builder) ----
.equ QR_KERNEL_SCISSOR_W0,      0xED000000
.equ QR_KERNEL_SCISSOR_W1,      0x00001000

# ---- pinned rdpq offsets (nm of the pinned rdpq build; cross-checked by the builder) ----
.equ QR_DMEM_OVL_DATA,          0x200
.equ QR_DMEM_OVL_CMD_TABLE,     0x210
.equ QR_DMEM_RDPQ_SYNCFULL,     0x2C0
.equ QR_DMEM_RDPQ_SYNCPOINT_ID, 0x2C8
.equ QR_DMEM_RDPQ_STATE_ADDR,   0x2D0
.equ QR_DMEM_RDPQ_SYNCPT_ADDR,  0x2D4
.equ QR_DMEM_RDPQ_ADDR_TABLE,   0x2D8
.equ QR_DMEM_RDPQ_CMD_PTR,      0x3F0
.equ QR_DMEM_DATA_END,          0x448
.equ QR_DMEM_CMD_STAGING,       0x450
.equ QR_IMEM_OVL_TEXT,          0x288
.equ QR_IMEM_TEXT_END,          0xEB8

# ---- the overlay header halves already in the pinned data (cross-checked by the builder) ----
.equ QR_OVL_STATE_START,        0x2C0
.equ QR_OVL_STATE_SIZE_M1,      303

# ---- segment sizes (bytes), as pinned by repo.ucode-qualify ----
.equ QR_KERNEL_TEXT_BYTES,      648
.equ QR_KERNEL_DATA_BYTES,      512
.equ QR_RDPQ_TEXT_BYTES,        3768
.equ QR_RDPQ_DATA_BYTES,        1096
.equ QR_OVL_TEXT_BYTES,         3120
.equ QR_OVL_DATA_BYTES,         584
.equ QR_OVL_DATA_DMA_BYTES,     592

# ---- overlay registration (table entry for id 1, id map nibbles 0xC..0xF, header patch) ----
.equ QR_OVL_DATA_TOP,           36
.equ QR_OVL_TEXT_LEN_M1,        3119
.equ QR_OVL_CMD_BASE,           0x180
.equ QR_OVL_FIRST_CMD,          0xC0
.equ QR_OVL_HEADER_W3,          0x0C2F0180
.equ QR_OVL_STATE_ADDR_OFF,     0x0D0
.equ QR_OVL_SYNCPT_ADDR_OFF,    0x0D4

# ---- RDRAM map (physical addresses) ----
.equ QR_PHYS_TEXT,              0x00100000
.equ QR_PHYS_DATA,              0x00100400
.equ QR_PHYS_STATE,             0x00100800
.equ QR_PHYS_HEADER,            0x00100900
.equ QR_PHYS_DUMMY,             0x00100910
.equ QR_PHYS_OVL_DATA,          0x00100A00
.equ QR_PHYS_OVL_SAVE,          0x00100D00
.equ QR_PHYS_OVL_TEXT,          0x00101000
.equ QR_PHYS_SYNCPOINT,         0x00102000
.equ QR_PHYS_SFSTATE,           0x00102100
.equ QR_PHYS_TEXELS,            0x00102200
.equ QR_PHYS_TARGET,            0x00110000
.equ QR_PHYS_RESULTS,           0x00180000
.equ QR_PHYS_QUEUE,             0x00200000
.equ QR_PHYS_HIGHQ,             0x00280000
.equ QR_PHYS_RDPBUF0,           0x00300000
.equ QR_PHYS_RDPBUF1,           0x00310000
.equ QR_RDPBUF_SIZE,            0x00010000

# ---- the authored RDP buffer fields of the kernel state image: DYN[1] is the first buffer used,
#      CURRENT = SENTINEL = 0, so the first send takes the buffer-switch path and the kernel itself
#      writes DP END (zero bytes), DP START and the first DP END ----
.equ QR_INIT_DYN0,              QR_PHYS_RDPBUF1
.equ QR_INIT_DYN1,              QR_PHYS_RDPBUF0
.equ QR_INIT_RDP_CURRENT,       0x00000000
.equ QR_INIT_RDP_SENTINEL,      0x00000000

# ---- the target: 32 by 32 RGBA16 (2 bytes per pixel), its authored fill and guard words ----
.equ QR_TARGET_WIDTH,           32
.equ QR_TARGET_HEIGHT,          32
.equ QR_TARGET_BYTES,           2048
.equ QR_TARGET_FILL,            0xC3C3C3C3
.equ QR_GUARD_BEFORE,           0x5AA55AA5
.equ QR_GUARD_AFTER,            0xA55AA55A

# ---- the authored fill of the first RDP buffer (words past the stream keep it) ----
.equ QR_RDPBUF_FILL,            0xA5A5A5A5
.equ QR_RDPBUF_FILL_WORDS,      128

# ---- syncpoint words written by the guest before each batch (ID, then the pad word) ----
.equ QR_SYNCPOINT_ID1,          0x5150D001
.equ QR_SYNCPOINT_ID2,          0x5150D002
.equ QR_SYNCPOINT_PAD,          0x00000000

# ---- eight authored RGBA16 texels (16 bytes) read by the TMEM loads ----
.equ QR_TEXEL_W0,               0x11112222
.equ QR_TEXEL_W1,               0x33334444
.equ QR_TEXEL_W2,               0x55556666
.equ QR_TEXEL_W3,               0x77778888

# ---- sizes (words unless named) ----
.equ QR_TEXT_WORDS,             162
.equ QR_DATA_WORDS,             128
.equ QR_STATE_WORDS,            56
.equ QR_OVL_DATA_WORDS,         146
.equ QR_OVL_DATA_DMA_WORDS,     148
.equ QR_OVL_TEXT_WORDS,         780
.equ QR_RESULTS_WORDS,          512
.equ QR_QUEUE_WORDS,            512
.equ QR_HIGHQ_WORDS,            64
.equ QR_TEXT_LEN_M1,            647
.equ QR_DATA_LEN_M1,            511
.equ QR_STATE_LEN_M1,           223
.equ QR_HEADER_LEN_M1,          15

# ---- queued rdpq commands, batch A in queue order (word 0, word 1) ----
.equ QR_Q_SOM1_W0,              0xEF000000
.equ QR_Q_SOM1_W1,              0x00000000
.equ QR_Q_DETACH_W0,            0xFF880000
.equ QR_Q_DETACH_W1,            0x00800000
.equ QR_Q_ZIMG_W0,              0xFE000000
.equ QR_Q_ZIMG_W1,              0x00800000
.equ QR_Q_NOOP_W0,              0xC0000000
.equ QR_Q_NOOP_W1,              0x00000000
.equ QR_Q_CIMG_W0,              0xFF10001F
.equ QR_Q_CIMG_W1,              0x00110000
.equ QR_Q_SCISSOREX_W0,         0xD2000000
.equ QR_Q_SCISSOREX_W1,         0x00080080
.equ QR_Q_SYNCLOAD_W0,          0xE6000000
.equ QR_Q_SYNCLOAD_W1,          0x00000000
.equ QR_Q_SYNCPIPE_W0,          0xE7000000
.equ QR_Q_SYNCPIPE_W1,          0x00000000
.equ QR_Q_SYNCTILE_W0,          0xE8000000
.equ QR_Q_SYNCTILE_W1,          0x00000000
.equ QR_Q_KEYGB_W0,             0xEA010020
.equ QR_Q_KEYGB_W1,             0x30405060
.equ QR_Q_KEYR_W0,              0xEB000000
.equ QR_Q_KEYR_W1,              0x00708090
.equ QR_Q_CONVERT_W0,           0xEC0A1B2C
.equ QR_Q_CONVERT_W1,           0x3D4E5F60
.equ QR_Q_PRIMDEPTH_W0,         0xEE000000
.equ QR_Q_PRIMDEPTH_W1,         0x12340056
.equ QR_Q_TEXIMG_W0,            0xFD100007
.equ QR_Q_TEXIMG_W1,            0x00102200
.equ QR_Q_TILE0_W0,             0xF5100400
.equ QR_Q_TILE0_W1,             0x00000000
.equ QR_Q_TILE1_W0,             0xF5100100
.equ QR_Q_TILE1_W1,             0x01000000
.equ QR_Q_TILESIZE_W0,          0xF2000000
.equ QR_Q_TILESIZE_W1,          0x0001C000
.equ QR_Q_LOADTILE_W0,          0xF4000000
.equ QR_Q_LOADTILE_W1,          0x0001C000
.equ QR_Q_LOADBLOCK_W0,         0xF3000000
.equ QR_Q_LOADBLOCK_W1,         0x00007000
.equ QR_Q_LOADTLUT_W0,          0xF0000000
.equ QR_Q_LOADTLUT_W1,          0x0100C000
.equ QR_Q_FOG_W0,               0xF8000000
.equ QR_Q_FOG_W1,               0x11223344
.equ QR_Q_BLEND_W0,             0xF9000000
.equ QR_Q_BLEND_W1,             0x55667788
.equ QR_Q_ENV_W0,               0xFB000000
.equ QR_Q_ENV_W1,               0x99AABBCC
.equ QR_Q_COMBINE_W0,           0xFC121824
.equ QR_Q_COMBINE_W1,           0xFF33FFFF
# the passthrough triangle (32 bytes): edge-only, YH = YM = YL = 0, so its row range is empty
.equ QR_Q_TRI_W0,               0xC8000000
.equ QR_Q_TRI_W1,               0x00000000
.equ QR_Q_TRI_W2,               0x00040000
.equ QR_Q_TRI_W3,               0x00000000
.equ QR_Q_TRI_W4,               0x00080000
.equ QR_Q_TRI_W5,               0x00000000
.equ QR_Q_TRI_W6,               0x000C0000
.equ QR_Q_TRI_W7,               0x00000000
.equ QR_Q_SOM2_W0,              0xEF300000
.equ QR_Q_SOM2_W1,              0x00000000
.equ QR_Q_SCISSOR_W0,           0xED000000
.equ QR_Q_SCISSOR_W1,           0x00080080
.equ QR_Q_FILLCOLOR_W0,         0xF7000000
.equ QR_Q_FILLCOLOR_W1,         0x00010001
.equ QR_Q_CLEAR_W0,             0xF607C07C
.equ QR_Q_CLEAR_W1,             0x00000000
.equ QR_Q_SYNCFULL_W0,          0xE9000000
.equ QR_Q_SYNCFULL_W1,          0x00000000

# ---- batch B in queue order: the 32-bit fill colour, the exclusive-bounds rectangle, SyncFull ----
.equ QR_Q_FILL32_W0,            0xD6000000
.equ QR_Q_FILL32_W1,            0xFF0000FF
.equ QR_Q_FILL32_WRONG_W1,      0x00FF00FF
.equ QR_Q_RECTEX_W0,            0xC2060060
.equ QR_Q_RECTEX_W1,            0x00020020

# ---- results block (byte offsets from QR_PHYS_RESULTS, big-endian words) ----
.equ R_VARIANT,                 0x000
.equ R_TIMEOUT,                 0x004
.equ R_BOOT_STATUS,             0x010
.equ R_BOOT_PC,                 0x014
.equ R_DONE,                    0x0F0
.equ R_SF_BASE,                 0x100
.equ R_SF_STRIDE,               0x040
.equ R_SF_SP_STATUS,            0x000
.equ R_SF_SP_PC,                0x004
.equ R_SF_MI_DP,                0x008
.equ R_SF_DPC_START,            0x00C
.equ R_SF_DPC_END,              0x010
.equ R_SF_DPC_CURRENT,          0x014
.equ R_SF_DPC_STATUS,           0x018
.equ R_SF_MI_DP_AFTER_ACK,      0x01C
.equ R_SF_STATE,                0x020
.equ R_SF_SP_STATUS_AFTER,      0x030
.equ QR_DONE_MAGIC,             0x51524450
.equ QR_VARIANT_MAIN,           0
.equ QR_VARIANT_WRONG,          1

# ---- timeout markers written to R_TIMEOUT (the wait that ran out; 0 means none) ----
.equ QR_TO_BOOT_HALT,           1
.equ QR_TO_BOOT_DMA,            2
.equ QR_TO_BOOT_IDLE,           3
.equ QR_TO_SYNC,                16
.equ QR_TO_IDLE,                32
.equ QR_TO_DP,                  48

# ---- wait bounds (loop iterations of the bounded wait macros) ----
.equ QR_WAIT_DMA,               200000
.equ QR_WAIT_BOOT,              400000
.equ QR_WAIT_SYNC,              400000
.equ QR_WAIT_DP,                4000000
