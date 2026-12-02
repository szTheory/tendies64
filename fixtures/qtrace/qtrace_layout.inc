# Authored constants of the Phase 13 queue tracer guest (fixtures/qtrace/qtrace.S).
# Assembler include: only "# comment" lines and ".set NAME, VALUE" lines. The oracle
# (qtrace_oracle.py) parses this file, so the guest and the expectations cannot
# disagree about an address. Nothing here is copied from any upstream file.

# ---- CPU-visible hardware addresses (KSEG1, uncached) ----
.set QT_UNCACHED,           0xA0000000
.set QT_SP_REGS,            0xA4040000
.set QT_SP_PC_REG,          0xA4080000
.set QT_MI_INTR,            0xA4300008

# ---- SP_STATUS write words (protocol constants, bit meanings in rsp-queue-tracer.md) ----
.set QT_ST_HALT_RSP,        0x00000002
.set QT_ST_SETUP,           0x00D2AA00
.set QT_ST_START,           0x00000005
.set QT_ST_FLUSH,           0x01000005
.set QT_ST_CLEAR_SYNC,      0x00002008

# ---- internal queue commands (protocol constants) ----
.set QT_CMD_NOOP,           0x01000000
.set QT_CMD_JUMP,           0x02000000
.set QT_CMD_CALL,           0x03000000
.set QT_CMD_RET,            0x04000000
.set QT_CMD_DMA,            0x05000000
.set QT_CMD_WS_SET_SIG0,    0x06000400
.set QT_CMD_WS_CLR0_SET1,   0x06001200
.set QT_CMD_TWS_SYNC,       0x08004010
.set QT_CMD_TWS_MASK,       0x00000200
.set QT_CMD_WRONG_OVERLAY,  0x10000000
.set QT_DMA_IN_DMEM,        0x00001800
.set QT_DMA_IN_FLAGS,       0x0000000C
.set QT_DMA_OUT_DMEM,       0x00000080
.set QT_DMA_OUT_FLAGS,      0xFFFF8000
.set QT_DMA_LEN_M1,         63

# ---- RDRAM map (physical addresses, 8-aligned) ----
.set QT_PHYS_TEXT,          0x00100000
.set QT_PHYS_DATA,          0x00100400
.set QT_PHYS_STATE,         0x00100800
.set QT_PHYS_HEADER,        0x00100900
.set QT_PHYS_DUMMY,         0x00100910
.set QT_PHYS_DMA_IN_SRC,    0x00100A00
.set QT_PHYS_DMA_OUT,       0x00110000
.set QT_PHYS_RESULTS,       0x00180000
.set QT_PHYS_QUEUE,         0x00200000
.set QT_PHYS_HIGHQ,         0x00280000
.set QT_PHYS_RDPBUF0,       0x00300000
.set QT_PHYS_RDPBUF1,       0x00310000
.set QT_RDPBUF_SIZE,        0x00010000

# ---- sizes (words unless named) ----
.set QT_TEXT_WORDS,         162
.set QT_DATA_WORDS,         128
.set QT_STATE_WORDS,        56
.set QT_RESULTS_WORDS,      2048
.set QT_QUEUE_WORDS,        2048
.set QT_HIGHQ_WORDS,        256
.set QT_TEXT_LEN_M1,        647
.set QT_DATA_LEN_M1,        511
.set QT_STATE_LEN_M1,       223
.set QT_HEADER_LEN_M1,      15

# ---- queue layout of the two cycles ----
.set QT_C2_OFFSET,          0x44
.set QT_SWEEP_QUEUE_START,  0x50
.set QT_SWEEP_COUNT,        256
.set QT_SWEEP_STRIDE,       16
.set QT_SWEEP_DELAY_BASE,   128
.set QT_SLED_NOPS,          384

# ---- results block (byte offsets from QT_PHYS_RESULTS, big-endian words) ----
.set R_VARIANT,             0x000
.set R_BOOT_STATUS,         0x010
.set R_BOOT_PC,             0x014
.set R_BOOT_DMA_BUSY,       0x018
.set R_C1_STATUS,           0x020
.set R_C1_PC,               0x024
.set R_C1_MI,               0x028
.set R_C1_STATUS_AFTER,     0x02C
.set R_C1_PC_AFTER,         0x030
.set R_C1_MI_AFTER,         0x034
.set R_C2_STATUS,           0x040
.set R_C2_PC,               0x044
.set R_C2_MI,               0x048
.set R_C2_STATUS_AFTER,     0x04C
.set R_C2_PC_AFTER,         0x050
.set R_C2_MI_AFTER,         0x054
.set R_W_STATUS,            0x060
.set R_W_PC,                0x064
.set R_W_MI,                0x068
.set R_W_STATUS2,           0x06C
.set R_W_PC2,               0x070
.set R_W_MI2,               0x074
.set R_DONE,                0x0F0
.set R_SWEEP_BASE,          0x1000
.set QT_DONE_MAGIC,         0x51545243

# ---- variant ids written to R_VARIANT ----
.set QT_VARIANT_MAIN,       0
.set QT_VARIANT_WRONG,      1
.set QT_VARIANT_SINGLE,     2

# ---- authored patterns (byte i of each; computed by the guest and by the oracle) ----
# DMA-in source, 64 bytes:  (0xA5 xor (7 * i)) and 0xFF
# banner replacement, 32 bytes:  (0x5A + 3 * i) and 0xFF

# ---- RDP buffer fields of the state image (never read: no RDP command is driven) ----
# buffer 0 at QT_PHYS_RDPBUF0, buffer 1 at QT_PHYS_RDPBUF1, current = buffer 0,
# sentinel = buffer 0 + QT_RDPBUF_SIZE (authored choice, 64 KiB buffers).
