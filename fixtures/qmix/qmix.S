/* Authored MIPS III guest for the Phase 14 mixer case (AUD-04).
 *
 * Claim wording: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest
 *
 * The guest drives the pinned queue kernel and the pinned mixer overlay (both embedded from the
 * ignored build directory with the assembler include-binary directive, never committed) by the
 * protocol of docs/spec/audio-mixer-cases.md, plays four of the rendered buffers through the audio
 * interface on the schedule written there, and records what the CPU can observe into an RDRAM
 * results block (layout in qmix_layout.inc). The expectations (fixtures/qmix/qmix_model.py and
 * fixtures/qmix/qmix.expected.json) were committed before this file. Copy-and-adapt of the Phase 13
 * guest fixtures/qtrace/qtrace.S (which stays unchanged): the bounded wait macros, the flush and the
 * boot are the same. No upstream text is reproduced; every constant is authored in the includes,
 * and no generated file is included (the builder cross-checks the pinned offsets against nm).
 * The guest never reads a value from the emulator to decide what to write: every wait is bounded,
 * and a bound that runs out stores a distinct marker at R_TIMEOUT and jumps to the completion break.
 *
 * Variants by assembler symbol:
 *   (none)              the accepted ROM
 *   QMIX_WRONG_SAMPLE   one authored sample of channel 0 differs (negative control); the schedule is
 *                       the same, so the comparison against the expected file must fail
 *   QMIX_VARIANTS       the resampling variants of plan 14-07 (docs/spec/audio-mixer-variants.md):
 *                       includes qmix_variants.inc (committed with its expectation before this path),
 *                       writes the variant waveforms and settings blocks instead of the base ones and
 *                       runs four commands, all played; every base line assembles unchanged without it
 */
        .set mips3
        .set noreorder
        .set noat

        .include "qmix_layout.inc"
.ifdef QMIX_VARIANTS
        .include "qmix_variants.inc"
.endif

/* ---- macros (the first eight as in the Phase 13 guest, with the MX_ names) ---------------- */

        .macro nops count
        .rept \count
        nop
        .endr
        .endm

/* store a 32-bit constant at base+off (clobbers $t0) */
        .macro put32 base, off, val
        li      $t0, \val
        sw      $t0, \off(\base)
        .endm

/* zero or fill \words words at uncached physical \phys with \val (clobbers $t4,$t5,$t6) */
        .macro fill_words phys, words, val
        li      $t4, MX_UNCACHED + \phys
        li      $t5, \words
        li      $t6, \val
1:      sw      $t6, 0($t4)
        addiu   $t5, $t5, -1
        bnez    $t5, 1b
        addiu   $t4, $t4, 4
        .endm

/* copy \words words from a guest-image symbol (read uncached) to uncached
   physical \phys (clobbers $t0,$t3,$t4,$t5,$t6) */
        .macro copy_words src, phys, words
        la      $t3, \src
        lui     $t6, 0x2000
        addu    $t3, $t3, $t6
        li      $t4, MX_UNCACHED + \phys
        li      $t5, \words
1:      lw      $t0, 0($t3)
        addiu   $t3, $t3, 4
        sw      $t0, 0($t4)
        addiu   $t5, $t5, -1
        bnez    $t5, 1b
        addiu   $t4, $t4, 4
        .endm

/* poll SP_DMA_BUSY until zero (bounded) */
        .macro wait_dma_idle
        li      $t2, 200000
1:      lw      $t0, 0x18($s0)
        beqz    $t0, 2f
        addiu   $t2, $t2, -1
        bnez    $t2, 1b
        nop
2:
        .endm

/* RDRAM to RSP DMA: SP_MEM_ADDR, SP_DRAM_ADDR, SP_RD_LEN, then wait idle */
        .macro dma_in mem, phys, lenm1
        li      $t0, \mem
        sw      $t0, 0x00($s0)
        li      $t0, \phys
        sw      $t0, 0x04($s0)
        li      $t0, \lenm1
        sw      $t0, 0x08($s0)
        wait_dma_idle
        .endm

/* poll SP_STATUS & mask == value (bounded) */
        .macro wait_status mask, value, count
        li      $t2, \count
1:      lw      $t0, 0x10($s0)
        andi    $t0, $t0, \mask
        xori    $t0, $t0, \value
        beqz    $t0, 2f
        addiu   $t2, $t2, -1
        bnez    $t2, 1b
        nop
2:
        .endm

/* poll until the RSP is halted with SP_PC == pcval (bounded) */
        .macro wait_halt_pc pcval, count
        li      $t2, \count
        li      $t1, MX_SP_PC_REG
1:      lw      $t0, 0x10($s0)
        andi    $t0, $t0, 1
        beqz    $t0, 3f
        nop
        lw      $t0, 0($t1)
        andi    $t0, $t0, 0xFFF
        xori    $t0, $t0, \pcval
        beqz    $t0, 2f
        nop
3:      addiu   $t2, $t2, -1
        bnez    $t2, 1b
        nop
2:
        .endm

/* a flush: the write, at least 10 nops, the same write again (11-tick spacing) */
        .macro flush
        li      $t0, MX_ST_FLUSH
        sw      $t0, 0x10($s0)
        nops    10
        sw      $t0, 0x10($s0)
        .endm

/* queue word store relative to the queue pointer $s2 */
        .macro qput off, val
        li      $t0, \val
        sw      $t0, \off($s2)
        .endm

/* ---- macros added for the mixer guest ------------------------------------------------------ */

/* after a bounded wait: $t2 == 0 means the bound ran out; store the marker and stop */
        .macro check_timeout marker
        bnez    $t2, 9f
        nop
        li      $t0, \marker
        sw      $t0, R_TIMEOUT($s1)
        b       finish
        nop
9:
        .endm

/* poll AI_STATUS until the full bit (31) is clear (bounded, the wait_status form) */
        .macro wait_ai_not_full count
        li      $t2, \count
1:      lw      $t0, 0x0C($s5)
        bgez    $t0, 2f
        addiu   $t2, $t2, -1
        bnez    $t2, 1b
        nop
2:
        .endm

/* poll AI_STATUS until full (31) and busy (30) are both clear (bounded, the wait_status form) */
        .macro wait_ai_idle count
        li      $t2, \count
1:      lw      $t0, 0x0C($s5)
        srl     $t0, $t0, 30
        beqz    $t0, 2f
        addiu   $t2, $t2, -1
        bnez    $t2, 1b
        nop
2:
        .endm

/* observation \n: MI_INTR & MI AI bit, then AI_STATUS & (full | busy) */
        .macro observe n
        li      $t1, MX_MI_INTR
        lw      $t0, 0($t1)
        andi    $t0, $t0, MX_MI_AI_BIT
        sw      $t0, R_AI_BASE + R_AI_STRIDE * \n($s1)
        lw      $t0, 0x0C($s5)
        li      $t1, MX_AI_STATUS_MASK
        and     $t0, $t0, $t1
        sw      $t0, R_AI_BASE + R_AI_STRIDE * \n + 4($s1)
        .endm

/* queue one buffer: AI_DRAM_ADDR then AI_LEN */
        .macro ai_submit phys
        li      $t0, \phys
        sw      $t0, 0x00($s5)
        li      $t0, MX_BUF_BYTES
        sw      $t0, 0x04($s5)
        .endm

/* acknowledge MI AI: any write to AI_STATUS */
        .macro ai_ack
        sw      $zero, 0x0C($s5)
        .endm

/* one channel record of a settings block at uncached \sbase (position 0 and loop length 0 come
   from the zero fill): step, length, waveform address, flags */
        .macro record sbase, c
        put32   \sbase, MX_RECORDS_OFFSET + MX_RECORD_BYTES * \c + 0x04, MX_CH\c\()_STEP
        put32   \sbase, MX_RECORDS_OFFSET + MX_RECORD_BYTES * \c + 0x08, MX_CH\c\()_LEN
        put32   \sbase, MX_RECORDS_OFFSET + MX_RECORD_BYTES * \c + 0x10, MX_CH\c\()_WAVE
        put32   \sbase, MX_RECORDS_OFFSET + MX_RECORD_BYTES * \c + 0x14, MX_CH\c\()_FLAGS
        .endm

/* the shared volume table at the start of a settings block */
        .macro volumes phys
        copy_words mx_volumes_l, \phys, 16
        copy_words mx_volumes_r, \phys + 64, 16
        .endm

/* mixer command \k: the 16-byte command and the syncpoint pair (first word written last), flush,
   wait for the syncpoint and the idle PC, record, clear the syncpoint, copy the positions */
        .macro mix k
        qput    0x04, MX_CMD\k\()_W1
        qput    0x08, MX_CMD\k\()_OUT
        qput    0x0C, MX_CMD\k\()_SETTINGS
        qput    0x14, MX_CMD_TWS_MASK
        qput    0x10, MX_CMD_TWS_SYNC
        qput    0x00, MX_CMD\k\()_W0
        flush
        wait_status 0x200, 0x200, 400000
        check_timeout MX_TO_SYNC + \k
        wait_halt_pc MX_SYM_WAKEUP, 400000
        check_timeout MX_TO_IDLE + \k
        lw      $t0, 0x10($s0)
        sw      $t0, R_CMD_BASE + R_CMD_STRIDE * \k + R_CMD_STATUS($s1)
        li      $t1, MX_SP_PC_REG
        lw      $t0, 0($t1)
        andi    $t0, $t0, 0xFFF
        sw      $t0, R_CMD_BASE + R_CMD_STRIDE * \k + R_CMD_PC($s1)
        li      $t0, MX_ST_CLEAR_SYNC
        sw      $t0, 0x10($s0)
        lw      $t0, 0x10($s0)
        sw      $t0, R_CMD_BASE + R_CMD_STRIDE * \k + R_CMD_STATUS_AFTER($s1)
        li      $t3, MX_UNCACHED + MX_CMD\k\()_SETTINGS + MX_RECORDS_OFFSET
        li      $t4, MX_UNCACHED + MX_PHYS_RESULTS + R_CMD_BASE + R_CMD_STRIDE * \k + R_CMD_POS
        li      $t5, MX_WAVE_COUNT
1:      lw      $t0, 0($t3)
        addiu   $t3, $t3, MX_RECORD_BYTES
        sw      $t0, 0($t4)
        addiu   $t5, $t5, -1
        bnez    $t5, 1b
        addiu   $t4, $t4, 4
        addiu   $s2, $s2, MX_BATCH_BYTES
        .endm

.ifdef QMIX_VARIANTS
/* one variant channel record (slot \s of variant \v) at uncached \sbase; position 0 from the zero fill */
        .macro vrecord sbase, v, s
        put32   \sbase, MX_RECORDS_OFFSET + MX_RECORD_BYTES * \s + 0x04, MV_V\v\()_S\s\()_STEP
        put32   \sbase, MX_RECORDS_OFFSET + MX_RECORD_BYTES * \s + 0x08, MV_V\v\()_S\s\()_LEN
        put32   \sbase, MX_RECORDS_OFFSET + MX_RECORD_BYTES * \s + 0x0C, MV_V\v\()_S\s\()_LOOP
        put32   \sbase, MX_RECORDS_OFFSET + MX_RECORD_BYTES * \s + 0x10, MV_V\v\()_S\s\()_WAVE
        put32   \sbase, MX_RECORDS_OFFSET + MX_RECORD_BYTES * \s + 0x14, MV_V\v\()_S\s\()_FLAGS
        .endm

/* variant mixer command \k: the mix macro with the MV_ command words */
        .macro vmix k
        qput    0x04, MV_CMD\k\()_W1
        qput    0x08, MV_CMD\k\()_OUT
        qput    0x0C, MV_CMD\k\()_SETTINGS
        qput    0x14, MX_CMD_TWS_MASK
        qput    0x10, MX_CMD_TWS_SYNC
        qput    0x00, MV_CMD\k\()_W0
        flush
        wait_status 0x200, 0x200, 400000
        check_timeout MX_TO_SYNC + \k
        wait_halt_pc MX_SYM_WAKEUP, 400000
        check_timeout MX_TO_IDLE + \k
        lw      $t0, 0x10($s0)
        sw      $t0, R_CMD_BASE + R_CMD_STRIDE * \k + R_CMD_STATUS($s1)
        li      $t1, MX_SP_PC_REG
        lw      $t0, 0($t1)
        andi    $t0, $t0, 0xFFF
        sw      $t0, R_CMD_BASE + R_CMD_STRIDE * \k + R_CMD_PC($s1)
        li      $t0, MX_ST_CLEAR_SYNC
        sw      $t0, 0x10($s0)
        lw      $t0, 0x10($s0)
        sw      $t0, R_CMD_BASE + R_CMD_STRIDE * \k + R_CMD_STATUS_AFTER($s1)
        li      $t3, MX_UNCACHED + MV_CMD\k\()_SETTINGS + MX_RECORDS_OFFSET
        li      $t4, MX_UNCACHED + MX_PHYS_RESULTS + R_CMD_BASE + R_CMD_STRIDE * \k + R_CMD_POS
        li      $t5, MX_WAVE_COUNT
1:      lw      $t0, 0($t3)
        addiu   $t3, $t3, MX_RECORD_BYTES
        sw      $t0, 0($t4)
        addiu   $t5, $t5, -1
        bnez    $t5, 1b
        addiu   $t4, $t4, 4
        addiu   $s2, $s2, MX_BATCH_BYTES
        .endm
.endif

/* ---- program ------------------------------------------------------------------------------- */

        .section .text.start, "ax"
        .globl  _start
_start:
        li      $s0, MX_SP_REGS
        li      $s1, MX_UNCACHED + MX_PHYS_RESULTS
        li      $s2, MX_UNCACHED + MX_PHYS_QUEUE
        li      $s5, MX_AI_REGS

        /* clear the results block, the queues, the dummy state and the saved-state scratch */
        fill_words MX_PHYS_RESULTS, MX_RESULTS_WORDS, 0
        fill_words MX_PHYS_QUEUE, MX_QUEUE_WORDS, 0
        fill_words MX_PHYS_HIGHQ, MX_HIGHQ_WORDS, 0
        fill_words MX_PHYS_DUMMY, 4, 0
        fill_words MX_PHYS_XVOL_SAVE, MX_XVOL_BYTES / 4, 0

.ifdef QMIX_VARIANTS
        put32   $s1, R_VARIANT, MV_VARIANT_ID
.else
.ifdef QMIX_WRONG_SAMPLE
        put32   $s1, R_VARIANT, MX_VARIANT_WRONG
.else
        put32   $s1, R_VARIANT, MX_VARIANT_MAIN
.endif
.endif

        /* output regions: the authored fill, then the OUTU neighbor words */
        fill_words MX_PHYS_OUT0, MX_OUT_REGION_BYTES / 4, MX_OUT_FILL
        fill_words MX_PHYS_OUT1, MX_OUT_REGION_BYTES / 4, MX_OUT_FILL
        fill_words MX_PHYS_OUT2, MX_OUT_REGION_BYTES / 4, MX_OUT_FILL
        fill_words MX_PHYS_OUT3, MX_OUT_REGION_BYTES / 4, MX_OUT_FILL
        fill_words MX_PHYS_OUTU_REGION, MX_OUT_REGION_BYTES / 4, MX_OUT_FILL
        li      $s3, MX_UNCACHED + MX_PHYS_OUTU
        put32   $s3, -4, MX_NEIGHBOR_BEFORE
        put32   $s3, MX_BUF_BYTES, MX_NEIGHBOR_AFTER

.ifdef QMIX_VARIANTS
        /* variant waveforms: zero every stride, then copy each channel's authored samples */
        fill_words MV_PHYS_WAVES, MV_WAVE_COUNT * MV_WAVE_STRIDE / 4, 0
        copy_words mv_v0_s0, MV_V0_S0_WAVE, MV_V0_S0_BYTES / 4
        copy_words mv_v0_s1, MV_V0_S1_WAVE, MV_V0_S1_BYTES / 4
        copy_words mv_v1_s0, MV_V1_S0_WAVE, MV_V1_S0_BYTES / 4
        copy_words mv_v1_s1, MV_V1_S1_WAVE, MV_V1_S1_BYTES / 4
        copy_words mv_v2_s0, MV_V2_S0_WAVE, MV_V2_S0_BYTES / 4
        copy_words mv_v2_s1, MV_V2_S1_WAVE, MV_V2_S1_BYTES / 4
        copy_words mv_v3_s0, MV_V3_S0_WAVE, MV_V3_S0_BYTES / 4
        copy_words mv_v3_s1, MV_V3_S1_WAVE, MV_V3_S1_BYTES / 4

        /* variant settings blocks S1 (V05), S2 (V20), S2U (V125), S3 (VLP): the base volume table and
           the two records of the command */
        fill_words MV_CMD0_SETTINGS, MX_SETTINGS_BYTES / 4, 0
        fill_words MV_CMD1_SETTINGS, MX_SETTINGS_BYTES / 4, 0
        fill_words MV_CMD2_SETTINGS, MX_SETTINGS_BYTES / 4, 0
        fill_words MV_CMD3_SETTINGS, MX_SETTINGS_BYTES / 4, 0
        volumes MV_CMD0_SETTINGS
        volumes MV_CMD1_SETTINGS
        volumes MV_CMD2_SETTINGS
        volumes MV_CMD3_SETTINGS
        li      $s3, MX_UNCACHED + MV_CMD0_SETTINGS
        vrecord $s3, 0, 0
        vrecord $s3, 0, 1
        li      $s3, MX_UNCACHED + MV_CMD1_SETTINGS
        vrecord $s3, 1, 0
        vrecord $s3, 1, 1
        li      $s3, MX_UNCACHED + MV_CMD2_SETTINGS
        vrecord $s3, 2, 0
        vrecord $s3, 2, 1
        li      $s3, MX_UNCACHED + MV_CMD3_SETTINGS
        vrecord $s3, 3, 0
        vrecord $s3, 3, 1
.else
        /* waveforms: zero every stride, then copy each channel's authored samples */
        fill_words MX_PHYS_WAVES, MX_WAVE_COUNT * MX_WAVE_STRIDE / 4, 0
        copy_words mx_wave0, MX_CH0_WAVE, MX_CH0_BYTES / 4
        copy_words mx_wave1, MX_CH1_WAVE, MX_CH1_BYTES / 4
        copy_words mx_wave2, MX_CH2_WAVE, MX_CH2_BYTES / 4
        copy_words mx_wave3, MX_CH3_WAVE, MX_CH3_BYTES / 4
        copy_words mx_wave4, MX_CH4_WAVE, MX_CH4_BYTES / 4
        copy_words mx_wave5, MX_CH5_WAVE, MX_CH5_BYTES / 4
        copy_words mx_wave6, MX_CH6_WAVE, MX_CH6_BYTES / 4
        copy_words mx_wave7, MX_CH7_WAVE, MX_CH7_BYTES / 4
        copy_words mx_wave8, MX_CH8_WAVE, MX_CH8_BYTES / 4

        /* settings blocks S1 (channel 0), S2 and S2U (channels 0 to 2), S3 (channels 0 to 8) */
        fill_words MX_PHYS_S1, MX_SETTINGS_BYTES / 4, 0
        fill_words MX_PHYS_S2, MX_SETTINGS_BYTES / 4, 0
        fill_words MX_PHYS_S2U, MX_SETTINGS_BYTES / 4, 0
        fill_words MX_PHYS_S3, MX_SETTINGS_BYTES / 4, 0
        volumes MX_PHYS_S1
        volumes MX_PHYS_S2
        volumes MX_PHYS_S2U
        volumes MX_PHYS_S3
        li      $s3, MX_UNCACHED + MX_PHYS_S1
        record  $s3, 0
        li      $s3, MX_UNCACHED + MX_PHYS_S2
        record  $s3, 0
        record  $s3, 1
        record  $s3, 2
        li      $s3, MX_UNCACHED + MX_PHYS_S2U
        record  $s3, 0
        record  $s3, 1
        record  $s3, 2
        li      $s3, MX_UNCACHED + MX_PHYS_S3
        record  $s3, 0
        record  $s3, 1
        record  $s3, 2
        record  $s3, 3
        record  $s3, 4
        record  $s3, 5
        record  $s3, 6
        record  $s3, 7
        record  $s3, 8
.endif

        /* guest-image copies: kernel text, kernel data, state image, overlay data and text */
        copy_words mx_kernel_text, MX_PHYS_TEXT, MX_TEXT_WORDS
        copy_words mx_kernel_data, MX_PHYS_DATA, MX_DATA_WORDS
        copy_words mx_kernel_data_state, MX_PHYS_STATE, MX_STATE_WORDS
        copy_words mx_overlay_data, MX_PHYS_OVL_DATA, MX_OVL_DATA_WORDS
        copy_words mx_overlay_text, MX_PHYS_OVL_TEXT, MX_OVL_TEXT_WORDS

        /* patch the state image (image offset = DMEM offset - 0x008): the Phase 13 patches, then
           the overlay table entry for id 1 and the id map byte for id 1 */
        li      $s3, MX_UNCACHED + MX_PHYS_STATE
        put32   $s3, 0x000, MX_PHYS_DUMMY          /* overlay slot 0 data address */
        put32   $s3, MX_IMAGE_TABLE_ID1, (MX_OVL_DATA_TOP << 24) | MX_PHYS_OVL_DATA
        put32   $s3, MX_IMAGE_IDMAP, MX_IMAGE_IDMAP_WORD
        put32   $s3, 0x070, MX_PHYS_QUEUE          /* lowpri slot, DMEM 0x078 */
        put32   $s3, 0x074, MX_PHYS_HIGHQ          /* highpri slot, DMEM 0x07C */
        put32   $s3, 0x0C0, MX_PHYS_RDPBUF0        /* RDP buffers, DMEM 0x0C8 and 0x0CC */
        put32   $s3, 0x0C4, MX_PHYS_RDPBUF1
        put32   $s3, 0x0C8, MX_PHYS_RDPBUF0        /* current, DMEM 0x0D0 */
        put32   $s3, 0x0CC, MX_PHYS_RDPBUF0+MX_RDPBUF_SIZE   /* sentinel, DMEM 0x0D4 */
        put32   $s3, MX_DMEM_RDRAM_PTR - MX_DMEM_OVERLAY_TABLE, MX_PHYS_QUEUE   /* queue pointer */

        /* patch the overlay data copy: header +4 saved-state scratch, +8 text address, +12 text
           length minus one and command base; then the filter state = the effective volumes */
        li      $s3, MX_UNCACHED + MX_PHYS_OVL_DATA
        put32   $s3, 0x004, MX_PHYS_XVOL_SAVE
        put32   $s3, 0x008, MX_PHYS_OVL_TEXT
        put32   $s3, 0x00C, MX_OVL_HEADER_W3
        copy_words mx_xvol_l, MX_PHYS_OVL_DATA + MX_XVOL_OFFSET, 16
        copy_words mx_xvol_r, MX_PHYS_OVL_DATA + MX_XVOL_OFFSET + 64, 16

        /* dummy header, 16 bytes: state_size 7, state address, then zeros */
        li      $s3, MX_UNCACHED + MX_PHYS_HEADER
        put32   $s3, 0x000, 0x00000007
        put32   $s3, 0x004, MX_PHYS_DUMMY
        sw      $zero, 0x008($s3)
        sw      $zero, 0x00C($s3)

        /* halt the RSP, SP_PC 0, then the four DMA transfers (IMEM text, DMEM data, state, header) */
        li      $t0, MX_ST_HALT_RSP
        sw      $t0, 0x10($s0)
        wait_status 0x1, 0x1, 200000
        check_timeout MX_TO_BOOT_HALT
        li      $t1, MX_SP_PC_REG
        sw      $zero, 0($t1)
        dma_in  0x1000, MX_PHYS_TEXT, MX_TEXT_LEN_M1
        check_timeout MX_TO_BOOT_DMA
        dma_in  0x0000, MX_PHYS_DATA, MX_DATA_LEN_M1
        check_timeout MX_TO_BOOT_DMA
        dma_in  0x0008, MX_PHYS_STATE, MX_STATE_LEN_M1
        check_timeout MX_TO_BOOT_DMA
        dma_in  0x0200, MX_PHYS_HEADER, MX_HEADER_LEN_M1
        check_timeout MX_TO_BOOT_DMA

        /* start: clear SIG0-4 and SIG7, set SIG5 and SIG6; SP_PC 0; clear halt and broke */
        li      $t0, MX_ST_SETUP
        sw      $t0, 0x10($s0)
        li      $t1, MX_SP_PC_REG
        sw      $zero, 0($t1)
        li      $t0, MX_ST_START
        sw      $t0, 0x10($s0)
        wait_halt_pc MX_SYM_WAKEUP, 400000
        check_timeout MX_TO_BOOT_IDLE

        /* boot idle observation */
        lw      $t0, 0x10($s0)
        sw      $t0, R_BOOT_STATUS($s1)
        li      $t1, MX_SP_PC_REG
        lw      $t0, 0($t1)
        andi    $t0, $t0, 0xFFF
        sw      $t0, R_BOOT_PC($s1)

.ifdef QMIX_VARIANTS
        /* variant schedule (docs/spec/audio-mixer-variants.md): V05 into OUT0, then the AI start */
        vmix    0
        put32   $s5, 0x10, MX_DACRATE
        put32   $s5, 0x14, MX_BITRATE
        put32   $s5, 0x08, 1
        ai_submit MV_CMD0_OUT
        observe 0

        /* V20 into OUT1 while OUT0 plays; OUT1 queued; observation 1 */
        vmix    1
        ai_submit MV_CMD1_OUT
        observe 1

        /* V125 into OUT2; not full; observation 2; acknowledge; observation 3; OUT2 queued; 4 */
        vmix    2
        wait_ai_not_full 4000000
        check_timeout MX_TO_AI_NOT_FULL + 0
        observe 2
        ai_ack
        observe 3
        ai_submit MV_CMD2_OUT
        observe 4

        /* VLP into OUT3; not full; observation 5; acknowledge; 6; OUT3 queued; 7 */
        vmix    3
        wait_ai_not_full 4000000
        check_timeout MX_TO_AI_NOT_FULL + 1
        observe 5
        ai_ack
        observe 6
        ai_submit MV_CMD3_OUT
        observe 7

        /* not full (OUT2 done, OUT3 promoted); observation 8; acknowledge; observation 9 */
        wait_ai_not_full 4000000
        check_timeout MX_TO_AI_NOT_FULL + 2
        observe 8
        ai_ack
        observe 9
.else
        /* schedule step 3: A1 into OUT0 */
        mix     0

        /* step 4: the rate pair and enable once, then OUT0 from idle; observation 0, no acknowledge */
        put32   $s5, 0x10, MX_DACRATE
        put32   $s5, 0x14, MX_BITRATE
        put32   $s5, 0x08, 1
        ai_submit MX_PHYS_OUT0
        observe 0

        /* step 5: A2 into OUT1 while OUT0 plays */
        mix     1

        /* step 6: OUT1 queued behind OUT0; observation 1 */
        ai_submit MX_PHYS_OUT1
        observe 1

        /* step 7: A2B into OUT2, the overlap interval (SP DMA in flight, two AI descriptors, MI AI
           pending on the family) */
        mix     2

        /* step 8: not full; observation 2; acknowledge; observation 3; OUT2 queued; observation 4 */
        wait_ai_not_full 4000000
        check_timeout MX_TO_AI_NOT_FULL + 0
        observe 2
        ai_ack
        observe 3
        ai_submit MX_PHYS_OUT2
        observe 4

        /* step 9: A3 into OUT3; not full; observation 5; acknowledge; observation 6; OUT3 queued;
           observation 7 */
        mix     3
        wait_ai_not_full 4000000
        check_timeout MX_TO_AI_NOT_FULL + 1
        observe 5
        ai_ack
        observe 6
        ai_submit MX_PHYS_OUT3
        observe 7

        /* step 10: A2U into OUTU (not played); not full; observation 8; acknowledge; observation 9 */
        mix     4
        wait_ai_not_full 4000000
        check_timeout MX_TO_AI_NOT_FULL + 2
        observe 8
        ai_ack
        observe 9
.endif

        /* step 11: idle; observation 10; the DMEM filter state (left then right, 128 bytes) */
        wait_ai_idle 4000000
        check_timeout MX_TO_AI_IDLE
        observe 10
        li      $t3, MX_SP_DMEM + MX_DMEM_XVOL_L
        li      $t4, MX_UNCACHED + MX_PHYS_RESULTS + R_XVOL
        li      $t5, MX_XVOL_BYTES / 4
1:      lw      $t0, 0($t3)
        addiu   $t3, $t3, 4
        sw      $t0, 0($t4)
        addiu   $t5, $t5, -1
        bnez    $t5, 1b
        addiu   $t4, $t4, 4

        put32   $s1, R_DONE, MX_DONE_MAGIC
finish:
        .globl  t64_qmix_completion
t64_qmix_completion:
        break
        nop
1:      b       1b
        nop

/* ---- authored tables and waveforms, and the embedded pinned segments ------------------------ */

        .section .rodata
        .include "qmix_waves.inc"
        .balign 8
mx_kernel_text:
        .incbin "rsp_queue.text.bin"
        .balign 8
mx_kernel_data:
        .incbin "rsp_queue.data.bin"
.set mx_kernel_data_state, mx_kernel_data + 8
        .balign 8
mx_overlay_data:                        /* the mixer data past the kernel prefix: 224 bytes */
        .incbin "rsp_mixer.data.bin", MX_KERNEL_DATA_BYTES, MX_OVL_DATA_BYTES
        .balign 8
mx_overlay_text:                        /* the mixer text past the kernel prefix: 2712 bytes */
        .incbin "rsp_mixer.text.bin", MX_KERNEL_TEXT_BYTES, MX_OVL_TEXT_BYTES
