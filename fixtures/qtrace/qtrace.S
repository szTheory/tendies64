/* Authored MIPS III guest for the Phase 13 queue tracer (RSP-08).
 *
 * The guest drives the pinned queue microcode (embedded from the ignored build
 * directory with the assembler include-binary directive, never committed) by
 * the protocol described in docs/spec/rsp-queue-tracer.md. It records what the
 * CPU can observe into an RDRAM results block (layout in qtrace_layout.inc).
 * The expectations live in qtrace_oracle.py and were committed before this file.
 * No upstream text is reproduced; every constant is authored in the include.
 *
 * Variants by assembler symbol:
 *   (none)                the accepted ROM: boot, cycle 1, cycle 2, sweep
 *   QTRACE_WRONG_OVERLAY  boot, then one batch whose first command carries a
 *                         wrong overlay id; no cycle batch, no sweep
 *   QTRACE_SINGLE_FLUSH   as the accepted ROM with flush B dropped in the sweep
 */
        .set mips3
        .set noreorder
        .set noat

        .include "qtrace_layout.inc"
        .include "qtrace_symbols.inc"

/* ---- macros ----------------------------------------------------------- */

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

/* zero or fill \words words at uncached physical \phys with \val (clobbers $t4,$t5) */
        .macro fill_words phys, words, val
        li      $t4, QT_UNCACHED + \phys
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
        li      $t4, QT_UNCACHED + \phys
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
        li      $t1, QT_SP_PC_REG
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

/* record SP_STATUS, SP_PC (12 bits) and the MI SP interrupt bit */
        .macro rec3 off_status, off_pc, off_mi
        lw      $t0, 0x10($s0)
        sw      $t0, \off_status($s1)
        li      $t1, QT_SP_PC_REG
        lw      $t0, 0($t1)
        andi    $t0, $t0, 0xFFF
        sw      $t0, \off_pc($s1)
        li      $t1, QT_MI_INTR
        lw      $t0, 0($t1)
        andi    $t0, $t0, 1
        sw      $t0, \off_mi($s1)
        .endm

/* a flush: the write, at least 10 nops, the same write again (11-tick spacing) */
        .macro flush
        li      $t0, QT_ST_FLUSH
        sw      $t0, 0x10($s0)
        nops    10
        sw      $t0, 0x10($s0)
        .endm

/* queue word store relative to the queue pointer $s2 */
        .macro qput off, val
        li      $t0, \val
        sw      $t0, \off($s2)
        .endm

/* ---- program ---------------------------------------------------------- */

        .section .text.start, "ax"
        .globl  _start
_start:
        li      $s0, QT_SP_REGS
        li      $s1, QT_UNCACHED + QT_PHYS_RESULTS
        li      $s2, QT_UNCACHED + QT_PHYS_QUEUE

        /* clear the results block, the queues and the dummy state; prefill the DMA-out target */
        fill_words QT_PHYS_RESULTS, QT_RESULTS_WORDS, 0
        fill_words QT_PHYS_QUEUE, QT_QUEUE_WORDS, 0
        fill_words QT_PHYS_HIGHQ, QT_HIGHQ_WORDS, 0
        fill_words QT_PHYS_DUMMY, 4, 0
        fill_words QT_PHYS_DMA_OUT, 16, 0xFFFFFFFF

.ifdef QTRACE_WRONG_OVERLAY
        put32   $s1, R_VARIANT, QT_VARIANT_WRONG
.else
.ifdef QTRACE_SINGLE_FLUSH
        put32   $s1, R_VARIANT, QT_VARIANT_SINGLE
.else
        put32   $s1, R_VARIANT, QT_VARIANT_MAIN
.endif
.endif

        /* guest-image copies: kernel text, kernel data, state image, patterns */
        copy_words qt_kernel_text, QT_PHYS_TEXT, QT_TEXT_WORDS
        copy_words qt_kernel_data, QT_PHYS_DATA, QT_DATA_WORDS
        copy_words qt_kernel_data_state, QT_PHYS_STATE, QT_STATE_WORDS
        copy_words qt_pattern_in, QT_PHYS_DMA_IN_SRC, 16

        /* patch the state image (image offset = DMEM offset - 0x008) */
        li      $s3, QT_UNCACHED + QT_PHYS_STATE
        put32   $s3, 0x000, QT_PHYS_DUMMY          /* overlay slot 0 data address */
        put32   $s3, 0x070, QT_PHYS_QUEUE          /* lowpri slot, DMEM 0x078 */
        put32   $s3, 0x074, QT_PHYS_HIGHQ          /* highpri slot, DMEM 0x07C */
        copy_words qt_pattern_out, QT_PHYS_STATE+0x078, 8   /* banner field, DMEM 0x080 */
        put32   $s3, 0x0C0, QT_PHYS_RDPBUF0        /* RDP buffers, DMEM 0x0C8 and 0x0CC */
        put32   $s3, 0x0C4, QT_PHYS_RDPBUF1
        put32   $s3, 0x0C8, QT_PHYS_RDPBUF0        /* current, DMEM 0x0D0 */
        put32   $s3, 0x0CC, QT_PHYS_RDPBUF0+QT_RDPBUF_SIZE   /* sentinel, DMEM 0x0D4 */
        put32   $s3, 0x0D8, QT_PHYS_QUEUE          /* queue pointer, DMEM 0x0E0 */

        /* dummy header, 16 bytes: state_size 7, state address, then zeros */
        li      $s3, QT_UNCACHED + QT_PHYS_HEADER
        put32   $s3, 0x000, 0x00000007
        put32   $s3, 0x004, QT_PHYS_DUMMY
        sw      $zero, 0x008($s3)
        sw      $zero, 0x00C($s3)

        /* halt the RSP, SP_PC 0, then the four DMA transfers (IMEM text, DMEM data, state, header) */
        li      $t0, QT_ST_HALT_RSP
        sw      $t0, 0x10($s0)
        wait_status 0x1, 0x1, 200000
        li      $t1, QT_SP_PC_REG
        sw      $zero, 0($t1)
        dma_in  0x1000, QT_PHYS_TEXT, QT_TEXT_LEN_M1     /* IMEM 0x000, halted: no beat covers a PC */
        dma_in  0x0000, QT_PHYS_DATA, QT_DATA_LEN_M1
        dma_in  0x0008, QT_PHYS_STATE, QT_STATE_LEN_M1
        dma_in  0x0200, QT_PHYS_HEADER, QT_HEADER_LEN_M1

        /* start: clear SIG0-4 and SIG7, set SIG5 and SIG6; SP_PC 0; clear halt and broke */
        li      $t0, QT_ST_SETUP
        sw      $t0, 0x10($s0)
        li      $t1, QT_SP_PC_REG
        sw      $zero, 0($t1)
        li      $t0, QT_ST_START
        sw      $t0, 0x10($s0)
        wait_halt_pc QT_SYM_WAKEUP, 400000

        /* boot idle observation */
        lw      $t0, 0x10($s0)
        sw      $t0, R_BOOT_STATUS($s1)
        li      $t1, QT_SP_PC_REG
        lw      $t0, 0($t1)
        andi    $t0, $t0, 0xFFF
        sw      $t0, R_BOOT_PC($s1)
        lw      $t0, 0x18($s0)
        sw      $t0, R_BOOT_DMA_BUSY($s1)

.ifdef QTRACE_WRONG_OVERLAY
        /* the only batch: a wrong overlay id as its FIRST command; the rest is zero */
        qput    0x00, QT_CMD_WRONG_OVERLAY
        flush
        wait_halt_pc QT_SYM_ASSERT_FAILED, 400000
        rec3    R_W_STATUS, R_W_PC, R_W_MI
        flush
        wait_halt_pc QT_SYM_ASSERT_FAILED, 400000
        rec3    R_W_STATUS2, R_W_PC2, R_W_MI2
.else

        /* cycle 1: one batch, set-SIG0 word only; the first word is written last */
        qput    0x04, QT_CMD_WS_SET_SIG0
        qput    0x08, QT_CMD_JUMP+QT_PHYS_QUEUE+0x14
        qput    0x0C, QT_CMD_NOOP
        qput    0x10, QT_CMD_RET
        qput    0x14, QT_CMD_CALL+QT_PHYS_QUEUE+0x0C
        qput    0x18, 0
        qput    0x1C, QT_CMD_DMA+QT_PHYS_DMA_IN_SRC
        qput    0x20, QT_DMA_IN_DMEM
        qput    0x24, QT_DMA_LEN_M1
        qput    0x28, QT_DMA_IN_FLAGS
        qput    0x2C, QT_CMD_DMA+QT_PHYS_DMA_OUT
        qput    0x30, QT_DMA_OUT_DMEM
        qput    0x34, QT_DMA_LEN_M1
        qput    0x38, QT_DMA_OUT_FLAGS
        qput    0x40, QT_CMD_TWS_MASK
        qput    0x3C, QT_CMD_TWS_SYNC
        qput    0x00, QT_CMD_NOOP
        flush
        wait_status 0x200, 0x200, 400000
        wait_halt_pc QT_SYM_WAKEUP, 400000
        rec3    R_C1_STATUS, R_C1_PC, R_C1_MI
        li      $t0, QT_ST_CLEAR_SYNC
        sw      $t0, 0x10($s0)
        rec3    R_C1_STATUS_AFTER, R_C1_PC_AFTER, R_C1_MI_AFTER

        /* cycle 2: one batch at queue offset 0x44, clear-SIG0-set-SIG1 word only */
        qput    QT_C2_OFFSET+0x08, QT_CMD_TWS_MASK
        qput    QT_C2_OFFSET+0x04, QT_CMD_TWS_SYNC
        qput    QT_C2_OFFSET+0x00, QT_CMD_WS_CLR0_SET1
        flush
        wait_status 0x200, 0x200, 400000
        wait_halt_pc QT_SYM_WAKEUP, 400000
        rec3    R_C2_STATUS, R_C2_PC, R_C2_MI
        li      $t0, QT_ST_CLEAR_SYNC
        sw      $t0, 0x10($s0)
        rec3    R_C2_STATUS_AFTER, R_C2_PC_AFTER, R_C2_MI_AFTER

        /* sweep: offsets 0..255; per offset flush A, delay N, write B, flush B */
        addiu   $s2, $s2, QT_SWEEP_QUEUE_START
        move    $s3, $zero
        li      $s4, QT_UNCACHED + QT_PHYS_RESULTS + R_SWEEP_BASE
sweep_loop:
        qput    0x04, QT_CMD_TWS_MASK            /* batch A: one syncpoint */
        qput    0x00, QT_CMD_TWS_SYNC
        flush
        la      $t0, sled_end                    /* delay of N nops: jump N slots before the end */
        addiu   $t1, $s3, QT_SWEEP_DELAY_BASE    /* N = QT_SWEEP_DELAY_BASE + index (plan 13-17) */
        sll     $t1, $t1, 2
        subu    $t0, $t0, $t1
        jr      $t0
        nop
sled:
        .rept QT_SLED_NOPS
        nop
        .endr
sled_end:
        qput    0x0C, QT_CMD_TWS_MASK            /* batch B at +8: one syncpoint */
        qput    0x08, QT_CMD_TWS_SYNC
.ifndef QTRACE_SINGLE_FLUSH
        flush
.endif
        move    $s5, $zero                       /* count syncpoint edges */
        li      $t2, 3000
edge_poll:
        lw      $t0, 0x10($s0)
        andi    $t0, $t0, 0x200
        beqz    $t0, edge_next
        nop
        addiu   $s5, $s5, 1
        li      $t0, QT_ST_CLEAR_SYNC
        sw      $t0, 0x10($s0)
        li      $t1, 2
        beq     $s5, $t1, edge_done
        nop
edge_next:
        addiu   $t2, $t2, -1
        bnez    $t2, edge_poll
        nop
edge_done:
.ifdef QTRACE_SINGLE_FLUSH
        /* resynchronise after a lost second write: the edge count stays recorded as one, a recovery
           flush makes the kernel consume the unread batch B word, its syncpoint is cleared here */
        li      $t1, 2
        beq     $s5, $t1, resync_done
        nop
        flush
        li      $t2, 3000
resync_poll:
        lw      $t0, 0x10($s0)
        andi    $t0, $t0, 0x200
        bnez    $t0, resync_clear
        nop
        addiu   $t2, $t2, -1
        bnez    $t2, resync_poll
        nop
resync_clear:
        li      $t0, QT_ST_CLEAR_SYNC
        sw      $t0, 0x10($s0)
resync_done:
.endif
        wait_halt_pc QT_SYM_WAKEUP, 4000
        sw      $s5, 0($s4)
        lw      $t0, 0x10($s0)
        sw      $t0, 4($s4)
        li      $t1, QT_SP_PC_REG
        lw      $t0, 0($t1)
        andi    $t0, $t0, 0xFFF
        sw      $t0, 8($s4)
        addiu   $s4, $s4, QT_SWEEP_STRIDE
        addiu   $s2, $s2, 16
        addiu   $s3, $s3, 1
        li      $t0, QT_SWEEP_COUNT
        bne     $s3, $t0, sweep_loop
        nop
.endif

        put32   $s1, R_DONE, QT_DONE_MAGIC
        .globl  t64_qtrace_completion
t64_qtrace_completion:
        break
        nop
1:      b       1b
        nop

/* ---- authored patterns and the embedded kernel image ------------------- */

        .section .rodata
        .balign 8
qt_pattern_in:                          /* byte i is (0xA5 xor 7 i) and 0xFF */
        .set    qt_i, 0
        .rept   64
        .byte   (0xA5 ^ (7 * qt_i)) & 0xFF
        .set    qt_i, qt_i + 1
        .endr
qt_pattern_out:                         /* byte i is (0x5A + 3 i) and 0xFF */
        .set    qt_i, 0
        .rept   32
        .byte   (0x5A + 3 * qt_i) & 0xFF
        .set    qt_i, qt_i + 1
        .endr
        .balign 8
qt_kernel_text:
        .incbin "rsp_queue.text.bin"
        .balign 8
qt_kernel_data:
        .incbin "rsp_queue.data.bin"
.set qt_kernel_data_state, qt_kernel_data + 8
