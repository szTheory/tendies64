# Authored constants of the Phase 15 triangle guest (fixtures/qtri/qtri.S, plan 15-08, VID-10) and of the
# independent rational model (fixtures/qtri/qtri_model.py), which parses this file, so the guest and the
# expectation cannot disagree about an address, a vertex or a command word.
# Assembler include: only "# comment" lines and ".equ NAME, VALUE" lines, where VALUE is a literal or a
# sum or difference of literals and earlier names. Nothing here is copied from any upstream file: the
# pinned offsets and sizes are numbers that the builder cross-checks against nm and the built segments
# of the pinned build (it fails when one differs); every other value is authored here.
# Copy-and-adapt of fixtures/qrdpq/qrdpq_layout.inc (which stays unchanged), with the QT_ prefix.

# ---- CPU-visible hardware addresses (KSEG1, uncached) ----
.equ QT_UNCACHED,               0xA0000000
.equ QT_SP_REGS,                0xA4040000
.equ QT_SP_PC_REG,              0xA4080000
.equ QT_SP_DMEM,                0xA4000000
.equ QT_DPC_REGS,               0xA4100000
.equ QT_MI_MODE,                0xA4300000
.equ QT_MI_INTR,                0xA4300008
.equ QT_MI_DP_BIT,              0x00000020
.equ QT_MI_CLEAR_DP,            0x00000800

# ---- SP_STATUS write words (the Phase 13 protocol constants, docs/spec/rsp-queue-tracer.md) ----
.equ QT_ST_HALT_RSP,            0x00000002
.equ QT_ST_SETUP,               0x00D2AA00
.equ QT_ST_START,               0x00000005
.equ QT_ST_FLUSH,               0x01000005
.equ QT_ST_CLEAR_SYNC,          0x00002008
.equ QT_ST_CLEAR_SIG1,          0x00000800
.equ QT_SP_SIGNAL_MASK,         0x00000300

# ---- queue words: the Phase 13 syncpoint pair ----
.equ QT_CMD_TWS_SYNC,           0x08004010
.equ QT_CMD_TWS_MASK,           0x00000200

# ---- pinned kernel offsets (nm of the pinned queue kernel; cross-checked by the builder) ----
.equ QT_SYM_WAKEUP,             0x018
.equ QT_DMEM_OVERLAY_TABLE,     0x008
.equ QT_DMEM_OVERLAY_IDMAP,     0x048
.equ QT_DMEM_RDPQ_OTHER_MODES,  0x0B8
.equ QT_DMEM_RDPQ_SCISSOR_RECT, 0x0C0
.equ QT_DMEM_RDPQ_DYN_BUFFERS,  0x0C8
.equ QT_DMEM_RDPQ_CURRENT,      0x0D0
.equ QT_DMEM_RDPQ_SENTINEL,     0x0D4
.equ QT_DMEM_RDPQ_FILL_COLOR,   0x0D8
.equ QT_DMEM_RDPQ_BITDEPTH,     0x0DC
.equ QT_DMEM_RDPQ_ONGOING,      0x0DD
.equ QT_DMEM_RDRAM_PTR,         0x0E0
.equ QT_DMEM_CURRENT_OVL,       0x0E4

# ---- state image offsets (image offset = DMEM offset - 0x008; the image covers DMEM 0x008..0x0E7) ----
.equ QT_IMAGE_BASE,             0x008
.equ QT_IMAGE_DUMMY,            0x000
.equ QT_IMAGE_TABLE_ID1,        0x004
.equ QT_IMAGE_IDMAP_CF,         0x04C
.equ QT_IMAGE_IDMAP_CF_WORD,    0x01010101
.equ QT_IMAGE_LOWPRI,           0x070
.equ QT_IMAGE_HIGHPRI,          0x074
.equ QT_IMAGE_DYN0,             0x0C0
.equ QT_IMAGE_DYN1,             0x0C4
.equ QT_IMAGE_CURRENT,          0x0C8
.equ QT_IMAGE_SENTINEL,         0x0CC
.equ QT_IMAGE_RDRAM_PTR,        0x0D8

# ---- the kernel data's initial scissor cache (pinned queue data; cross-checked by the builder) ----
.equ QT_KERNEL_SCISSOR_W0,      0xED000000
.equ QT_KERNEL_SCISSOR_W1,      0x00001000

# ---- pinned rdpq offsets (nm of the pinned rdpq build; cross-checked by the builder) ----
.equ QT_DMEM_OVL_DATA,          0x200
.equ QT_DMEM_OVL_CMD_TABLE,     0x210
.equ QT_DMEM_RDPQ_SYNCFULL,     0x2C0
.equ QT_DMEM_RDPQ_SYNCPOINT_ID, 0x2C8
.equ QT_DMEM_RDPQ_STATE_ADDR,   0x2D0
.equ QT_DMEM_RDPQ_SYNCPT_ADDR,  0x2D4
.equ QT_DMEM_RDPQ_ADDR_TABLE,   0x2D8
.equ QT_DMEM_RDPQ_TRI_DATA0,    0x390
.equ QT_DMEM_RDPQ_TRI_DATA1,    0x3B0
.equ QT_DMEM_RDPQ_TRI_DATA2,    0x3D0
.equ QT_DMEM_RDPQ_CMD_PTR,      0x3F0
.equ QT_DMEM_DATA_END,          0x448
.equ QT_DMEM_CMD_STAGING,       0x450
.equ QT_IMEM_OVL_TEXT,          0x288
.equ QT_IMEM_TEXT_END,          0xEB8

# ---- the overlay header halves already in the pinned data (cross-checked by the builder) ----
.equ QT_OVL_STATE_START,        0x2C0
.equ QT_OVL_STATE_SIZE_M1,      303

# ---- segment sizes (bytes), as pinned by repo.ucode-qualify ----
.equ QT_KERNEL_TEXT_BYTES,      648
.equ QT_KERNEL_DATA_BYTES,      512
.equ QT_RDPQ_TEXT_BYTES,        3768
.equ QT_RDPQ_DATA_BYTES,        1096
.equ QT_OVL_TEXT_BYTES,         3120
.equ QT_OVL_DATA_BYTES,         584
.equ QT_OVL_DATA_DMA_BYTES,     592

# ---- overlay registration (table entry for id 1, id map nibbles 0xC..0xF, header patch) ----
.equ QT_OVL_DATA_TOP,           36
.equ QT_OVL_TEXT_LEN_M1,        3119
.equ QT_OVL_CMD_BASE,           0x180
.equ QT_OVL_FIRST_CMD,          0xC0
.equ QT_OVL_HEADER_W3,          0x0C2F0180
.equ QT_OVL_STATE_ADDR_OFF,     0x0D0
.equ QT_OVL_SYNCPT_ADDR_OFF,    0x0D4

# ---- RDRAM map (physical addresses) ----
.equ QT_PHYS_TEXT,              0x00100000
.equ QT_PHYS_DATA,              0x00100400
.equ QT_PHYS_STATE,             0x00100800
.equ QT_PHYS_HEADER,            0x00100900
.equ QT_PHYS_DUMMY,             0x00100910
.equ QT_PHYS_OVL_DATA,          0x00100A00
.equ QT_PHYS_OVL_SAVE,          0x00100D00
.equ QT_PHYS_OVL_TEXT,          0x00101000
.equ QT_PHYS_SYNCPOINT,         0x00102000
.equ QT_PHYS_SFSTATE,           0x00102100
.equ QT_PHYS_TARGET,            0x00110000
.equ QT_PHYS_RESULTS,           0x00180000
.equ QT_PHYS_QUEUE,             0x00200000
.equ QT_PHYS_HIGHQ,             0x00280000
.equ QT_PHYS_RDPBUF0,           0x00300000
.equ QT_PHYS_RDPBUF1,           0x00310000
.equ QT_RDPBUF_SIZE,            0x00010000

# ---- the authored RDP buffer fields of the kernel state image (the qrdpq driver setup contract:
#      DYN[1] is the first buffer used, CURRENT = SENTINEL = 0) ----
.equ QT_INIT_DYN0,              QT_PHYS_RDPBUF1
.equ QT_INIT_DYN1,              QT_PHYS_RDPBUF0
.equ QT_INIT_RDP_CURRENT,       0x00000000
.equ QT_INIT_RDP_SENTINEL,      0x00000000

# ---- the target: 16 by 16 RGBA16 (2 bytes per pixel), its authored fill and guard words ----
.equ QT_TARGET_WIDTH,           16
.equ QT_TARGET_HEIGHT,          16
.equ QT_TARGET_BYTES,           512
.equ QT_TARGET_FILL,            0xC3C3C3C3
.equ QT_GUARD_BEFORE,           0x5AA55AA5
.equ QT_GUARD_AFTER,            0xA55AA55A

# ---- the authored fill of the first RDP buffer (words past the stream keep it) ----
.equ QT_RDPBUF_FILL,            0xA5A5A5A5
.equ QT_RDPBUF_FILL_WORDS,      64

# ---- syncpoint words written by the guest before the batch (ID, then the pad word) ----
.equ QT_SYNCPOINT_ID,           0x5154D001
.equ QT_SYNCPOINT_PAD,          0x00000000

# ---- the triangle: three vertices in quarter pixels (signed 13.2, X then Y), research R-7 ----
.equ QT_VTX_A_X,                32
.equ QT_VTX_A_Y,                0
.equ QT_VTX_B_X,                0
.equ QT_VTX_B_Y,                16
.equ QT_VTX_C_X,                32
.equ QT_VTX_C_Y,                32
# QTRI_WRONG_VERTEX moves vertex B right by this many quarter pixels (2 pixels)
.equ QT_WRONG_B_DX,             8

# ---- the colours: primitive RGBA8888, its RGBA5551 packing, the 32-bit fill colour of the clear ----
.equ QT_PRIM_RGBA,              0x00FF00FF
.equ QT_TRI_COLOUR16,           0x07C1
.equ QT_FILL_COLOR,             0x00010001
.equ QT_CLEAR_COLOUR16,         0x0001

# ---- sizes (words unless named) ----
.equ QT_TEXT_WORDS,             162
.equ QT_DATA_WORDS,             128
.equ QT_STATE_WORDS,            56
.equ QT_OVL_DATA_WORDS,         146
.equ QT_OVL_DATA_DMA_WORDS,     148
.equ QT_OVL_TEXT_WORDS,         780
.equ QT_RESULTS_WORDS,          512
.equ QT_QUEUE_WORDS,            512
.equ QT_HIGHQ_WORDS,            64
.equ QT_TEXT_LEN_M1,            647
.equ QT_DATA_LEN_M1,            511
.equ QT_STATE_LEN_M1,           223
.equ QT_HEADER_LEN_M1,          15

# ---- queued rdpq commands in queue order (word 0, word 1) ----
# SetOtherModes one-cycle: cycle type 0 (bits 53..52), RGB dither select 3 (bits 39..38) and alpha
# dither select 3 (bits 37..36), both "disabled"; every other mode bit zero
.equ QT_Q_SOM1_W0,              0xEF0000F0
.equ QT_Q_SOM1_W1,              0x00000000
# SetColorImage: format 0 (RGBA), size 2 (16-bit), width 16 (field 15), the target address
.equ QT_Q_CIMG_W0,              0xFF10000F
.equ QT_Q_CIMG_W1,              QT_PHYS_TARGET
# SetScissor with exclusive bounds (overlay id 0xD2): XH = YH = 0, XL = YL = 16.0 (10.2: 0x040)
.equ QT_Q_SCISSOREX_W0,         0xD2000000
.equ QT_Q_SCISSOREX_W1,         0x00040040
# SetOtherModes fill cycle (cycle type 3), then the passthrough SetScissor with the same bounds, the
# fill colour and the clear of the whole target (fill-cycle inclusive bounds 0..15.0)
.equ QT_Q_SOMFILL_W0,           0xEF300000
.equ QT_Q_SOMFILL_W1,           0x00000000
.equ QT_Q_SCISSOR_W0,           0xED000000
.equ QT_Q_SCISSOR_W1,           0x00040040
.equ QT_Q_FILLCOLOR_W0,         0xF7000000
.equ QT_Q_FILLCOLOR_W1,         QT_FILL_COLOR
.equ QT_Q_CLEAR_W0,             0xF603C03C
.equ QT_Q_CLEAR_W1,             0x00000000
# SetOtherModes one-cycle again (the same word as the first)
.equ QT_Q_SOM2_W0,              QT_Q_SOM1_W0
.equ QT_Q_SOM2_W1,              QT_Q_SOM1_W1
# SetCombine (wire byte 0xFC, passthrough): both cycles RGB (A,B,C,D) = (15,15,31,3) and alpha
# (A,B,C,D) = (7,7,7,3): zero, zero, zero, primitive (selector table of the Phase 7 raw contract)
.equ QT_Q_COMBINE_W0,           0xFCFFFFFF
.equ QT_Q_COMBINE_W1,           0xFFFDF6FB
# SetPrimColor: minimum level 0, LOD fraction 0, RGBA in word 1
.equ QT_Q_PRIM_W0,              0xFA000000
.equ QT_Q_PRIM_W1,              QT_PRIM_RGBA
.equ QT_Q_SYNCFULL_W0,          0xE9000000
.equ QT_Q_SYNCFULL_W1,          0x00000000

# ---- the triangle-data command (overlay id 0xDF, 28 bytes = 7 words) and the triangle (0xDE, 4 bytes) ----
# Authored from the pinned overlay source read locally (protocol facts, no text copied): the 0xDF handler
# stores its words 1..6 at (vertex slot base + the low 12 bits of word 0), so the slot field is the DMEM
# distance of the slot from the first slot; it forces byte 7 of the vertex (the trivial-reject byte) to
# 0xFF; byte 6 is the clip byte, which must be zero for no clipping. The 0xDE handler sends the three
# slots in order with culling disabled; the low 16 bits of its word are the high half of RDP word 0
# (raw opcode 0x08 edge-only, tile 0); the routine ORs in the left flag (bit 7) and the mode level bits.
.equ QT_TRI_SLOT1,              QT_DMEM_RDPQ_TRI_DATA0 - QT_DMEM_RDPQ_TRI_DATA0
.equ QT_TRI_SLOT2,              QT_DMEM_RDPQ_TRI_DATA1 - QT_DMEM_RDPQ_TRI_DATA0
.equ QT_TRI_SLOT3,              QT_DMEM_RDPQ_TRI_DATA2 - QT_DMEM_RDPQ_TRI_DATA0
.equ QT_Q_TD_CMD,               0xDF000000
# vertex words: X/Y = (X << 16) | Y in quarter pixels, Z word = Z 0, clip byte 0, byte 7 0 (forced
# to 0xFF by the handler), RGBA, S/T, W and INV_W all zero (unused by the edge-only packet)
.equ QT_Q_TD1_XY,               0x00200000
.equ QT_Q_TD2_XY,               0x00000010
.equ QT_Q_TD2_XY_WRONG,         0x00080010
.equ QT_Q_TD3_XY,               0x00200020
.equ QT_Q_TD_Z,                 0x00000000
.equ QT_Q_TD_RGBA,              0x00000000
.equ QT_Q_TD_ST,                0x00000000
.equ QT_Q_TD_W,                 0x00000000
.equ QT_Q_TD_INVW,              0x00000000
.equ QT_Q_TRI_W0,               0xDE000800

# ---- results block (byte offsets from QT_PHYS_RESULTS, big-endian words) ----
.equ R_VARIANT,                 0x000
.equ R_TIMEOUT,                 0x004
.equ R_BOOT_STATUS,             0x010
.equ R_BOOT_PC,                 0x014
.equ R_DONE,                    0x0F0
.equ R_SF_BASE,                 0x100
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
.equ QT_DONE_MAGIC,             0x51545249
.equ QT_VARIANT_MAIN,           0
.equ QT_VARIANT_WRONG,          1

# ---- timeout markers written to R_TIMEOUT (the wait that ran out; 0 means none) ----
.equ QT_TO_BOOT_HALT,           1
.equ QT_TO_BOOT_DMA,            2
.equ QT_TO_BOOT_IDLE,           3
.equ QT_TO_SYNC,                16
.equ QT_TO_IDLE,                32
.equ QT_TO_DP,                  48

# ---- wait bounds (loop iterations of the bounded wait macros) ----
.equ QT_WAIT_DMA,               200000
.equ QT_WAIT_BOOT,              400000
.equ QT_WAIT_SYNC,              400000
.equ QT_WAIT_DP,                4000000
