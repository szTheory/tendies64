/* Authored MIPS III guest for the Phase 15 triangle case (VID-10, plan 15-08).
 *
 * Claim wording: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest
 *
 * The guest drives the pinned queue kernel and the pinned rdpq overlay (both embedded from the ignored
 * build directory with the assembler include-binary directive, never committed). It registers the
 * overlay for command ids 0xC0 to 0xFF, queues one batch that clears a 16 by 16 RGBA16 target and sends
 * one flat triangle through the overlay's triangle-data and triangle commands, and records what the CPU
 * can observe into an RDRAM results block (layout in qtri_layout.inc). The expectations
 * (fixtures/qtri/qtri_model.py, fixtures/qtri/qtri.expected.json and docs/spec/triangle-reference.md)
 * were committed before this file. Copy-and-adapt of the Phase 15 rdpq guest fixtures/qrdpq/qrdpq.S
 * (which stays unchanged): the bounded wait macros, the flush, the boot and the SyncFull handling are the
 * same. No upstream text is reproduced; every constant is authored in the include, and no generated file
 * is included (the builder cross-checks the pinned offsets against nm and the built segments).
 * The guest never reads a value from the emulator to decide what to write and never writes a DPC
 * register: every wait is bounded, and a bound that runs out stores a distinct marker at R_TIMEOUT and
 * jumps to the completion break. It waits on the syncpoint signal, the kernel idle PC and MI DP pending,
 * never on DPC status bit 6.
 *
 * Variants by assembler symbol:
 *   (none)               the accepted ROM
 *   QTRI_WRONG_VERTEX    vertex B moves right by QT_WRONG_B_DX quarter pixels (negative control); the
 *                        schedule is the same, so the comparison against the expected file must fail
 */
        .set mips3
        .set noreorder
        .set noat

        .include "qtri_layout.inc"

/* ---- macros (as in the rdpq guest, with the QT_ names) ---------------------------------------- */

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
        li      $t2, QT_WAIT_DMA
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

/* a flush: the write, at least 10 nops, the same write again (11-tick spacing) */
        .macro flush
        li      $t0, QT_ST_FLUSH
        sw      $t0, 0x10($s0)
        nops    10
        sw      $t0, 0x10($s0)
        .endm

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

/* poll MI_INTR until the DP bit is set (bounded, the wait_status form) */
        .macro wait_mi_dp count
        li      $t2, \count
1:      lw      $t0, 0x08($s5)
        andi    $t0, $t0, QT_MI_DP_BIT
        bnez    $t0, 2f
        addiu   $t2, $t2, -1
        bnez    $t2, 1b
        nop
2:
        .endm

/* queue words relative to the queue base $s2 at the running assembler offset QOFF.
   The batch's first command's word 0 is written last (qfirst_w1 ... qfirst_w0). */
        .set    QOFF, 0
        .set    QFIRST, 0

        .macro qcmd stem
        li      $t0, QT_Q_\stem\()_W1
        sw      $t0, QOFF+4($s2)
        li      $t0, QT_Q_\stem\()_W0
        sw      $t0, QOFF($s2)
        .set    QOFF, QOFF+8
        .endm

        .macro qfirst_w1 w1
        .set    QFIRST, QOFF
        li      $t0, \w1
        sw      $t0, QOFF+4($s2)
        .set    QOFF, QOFF+8
        .endm

        .macro qfirst_w0 w0
        li      $t0, \w0
        sw      $t0, QFIRST($s2)
        .endm

/* the 28-byte triangle-data command (overlay id 0xDF): words 1 to 6 (X/Y, Z, RGBA, S/T, W, INV_W),
   then word 0 (the id and the slot field) */
        .macro qtridata slot, xy
        li      $t0, \xy
        sw      $t0, QOFF+4($s2)
        li      $t0, QT_Q_TD_Z
        sw      $t0, QOFF+8($s2)
        li      $t0, QT_Q_TD_RGBA
        sw      $t0, QOFF+12($s2)
        li      $t0, QT_Q_TD_ST
        sw      $t0, QOFF+16($s2)
        li      $t0, QT_Q_TD_W
        sw      $t0, QOFF+20($s2)
        li      $t0, QT_Q_TD_INVW
        sw      $t0, QOFF+24($s2)
        li      $t0, QT_Q_TD_CMD + \slot
        sw      $t0, QOFF($s2)
        .set    QOFF, QOFF+28
        .endm

/* the 4-byte triangle command (overlay id 0xDE) */
        .macro qtri
        li      $t0, QT_Q_TRI_W0
        sw      $t0, QOFF($s2)
        .set    QOFF, QOFF+4
        .endm

/* the Phase 13 syncpoint pair */
        .macro qtws
        li      $t0, QT_CMD_TWS_MASK
        sw      $t0, QOFF+4($s2)
        li      $t0, QT_CMD_TWS_SYNC
        sw      $t0, QOFF($s2)
        .set    QOFF, QOFF+8
        .endm

/* the syncpoint words the SyncFull handler reads: id, then the pad word */
        .macro syncpoint id
        li      $s3, QT_UNCACHED + QT_PHYS_SYNCPOINT
        put32   $s3, 0x000, \id
        put32   $s3, 0x004, QT_SYNCPOINT_PAD
        .endm

/* end of the batch: flush; wait for the syncpoint, the idle PC and MI DP pending; record SP status and
   PC, MI DP, the four DPC registers; acknowledge DP and record MI DP again; copy the 16 SyncFull state
   bytes; clear SIG1 and the syncpoint; record SP status */
        .macro batch_end
        flush
        wait_status 0x200, 0x200, QT_WAIT_SYNC
        check_timeout QT_TO_SYNC
        wait_halt_pc QT_SYM_WAKEUP, QT_WAIT_SYNC
        check_timeout QT_TO_IDLE
        wait_mi_dp QT_WAIT_DP
        check_timeout QT_TO_DP
        lw      $t0, 0x10($s0)
        sw      $t0, R_SF_BASE + R_SF_SP_STATUS($s1)
        li      $t1, QT_SP_PC_REG
        lw      $t0, 0($t1)
        andi    $t0, $t0, 0xFFF
        sw      $t0, R_SF_BASE + R_SF_SP_PC($s1)
        lw      $t0, 0x08($s5)
        andi    $t0, $t0, QT_MI_DP_BIT
        sw      $t0, R_SF_BASE + R_SF_MI_DP($s1)
        lw      $t0, 0x00($s4)
        sw      $t0, R_SF_BASE + R_SF_DPC_START($s1)
        lw      $t0, 0x04($s4)
        sw      $t0, R_SF_BASE + R_SF_DPC_END($s1)
        lw      $t0, 0x08($s4)
        sw      $t0, R_SF_BASE + R_SF_DPC_CURRENT($s1)
        lw      $t0, 0x0C($s4)
        sw      $t0, R_SF_BASE + R_SF_DPC_STATUS($s1)
        li      $t0, QT_MI_CLEAR_DP
        sw      $t0, 0x00($s5)
        lw      $t0, 0x08($s5)
        andi    $t0, $t0, QT_MI_DP_BIT
        sw      $t0, R_SF_BASE + R_SF_MI_DP_AFTER_ACK($s1)
        li      $t3, QT_UNCACHED + QT_PHYS_SFSTATE
        li      $t4, QT_UNCACHED + QT_PHYS_RESULTS + R_SF_BASE + R_SF_STATE
        li      $t5, 4
1:      lw      $t0, 0($t3)
        addiu   $t3, $t3, 4
        sw      $t0, 0($t4)
        addiu   $t5, $t5, -1
        bnez    $t5, 1b
        addiu   $t4, $t4, 4
        li      $t0, QT_ST_CLEAR_SIG1
        sw      $t0, 0x10($s0)
        li      $t0, QT_ST_CLEAR_SYNC
        sw      $t0, 0x10($s0)
        lw      $t0, 0x10($s0)
        sw      $t0, R_SF_BASE + R_SF_SP_STATUS_AFTER($s1)
        .endm

/* ---- program ------------------------------------------------------------------------------- */

        .section .text.start, "ax"
        .globl  _start
_start:
        li      $s0, QT_SP_REGS
        li      $s1, QT_UNCACHED + QT_PHYS_RESULTS
        li      $s2, QT_UNCACHED + QT_PHYS_QUEUE
        li      $s4, QT_DPC_REGS
        li      $s5, QT_MI_MODE

        /* step 1: clear the results block, the queues, the dummy state, the saved-state scratch, the
           SyncFull state target and the overlay data region (592 bytes) */
        fill_words QT_PHYS_RESULTS, QT_RESULTS_WORDS, 0
        fill_words QT_PHYS_QUEUE, QT_QUEUE_WORDS, 0
        fill_words QT_PHYS_HIGHQ, QT_HIGHQ_WORDS, 0
        fill_words QT_PHYS_DUMMY, 4, 0
        fill_words QT_PHYS_OVL_SAVE, (QT_OVL_STATE_SIZE_M1 + 1) / 4, 0
        fill_words QT_PHYS_SFSTATE, 4, 0
        fill_words QT_PHYS_OVL_DATA, QT_OVL_DATA_DMA_WORDS, 0
.ifdef QTRI_WRONG_VERTEX
        put32   $s1, R_VARIANT, QT_VARIANT_WRONG
.else
        put32   $s1, R_VARIANT, QT_VARIANT_MAIN
.endif
        /* the target's authored fill and guard words, the RDP buffer fill */
        fill_words QT_PHYS_TARGET, QT_TARGET_BYTES / 4, QT_TARGET_FILL
        li      $s3, QT_UNCACHED + QT_PHYS_TARGET
        put32   $s3, -4, QT_GUARD_BEFORE
        put32   $s3, QT_TARGET_BYTES, QT_GUARD_AFTER
        fill_words QT_PHYS_RDPBUF0, QT_RDPBUF_FILL_WORDS, QT_RDPBUF_FILL

        /* step 2: guest-image copies: kernel text, kernel data, state image, overlay data and text */
        copy_words qt_kernel_text, QT_PHYS_TEXT, QT_TEXT_WORDS
        copy_words qt_kernel_data, QT_PHYS_DATA, QT_DATA_WORDS
        copy_words qt_kernel_data_state, QT_PHYS_STATE, QT_STATE_WORDS
        copy_words qt_overlay_data, QT_PHYS_OVL_DATA, QT_OVL_DATA_WORDS
        copy_words qt_overlay_text, QT_PHYS_OVL_TEXT, QT_OVL_TEXT_WORDS
        /* patch the state image (image offset = DMEM offset - 0x008): the Phase 13 patches, the
           overlay table entry for index 1, the id map bytes for nibbles 0xC..0xF and the RDP buffer
           fields of the authored driver setup contract */
        li      $s3, QT_UNCACHED + QT_PHYS_STATE
        put32   $s3, QT_IMAGE_DUMMY, QT_PHYS_DUMMY
        put32   $s3, QT_IMAGE_TABLE_ID1, (QT_OVL_DATA_TOP << 24) | QT_PHYS_OVL_DATA
        put32   $s3, QT_IMAGE_IDMAP_CF, QT_IMAGE_IDMAP_CF_WORD
        put32   $s3, QT_IMAGE_LOWPRI, QT_PHYS_QUEUE
        put32   $s3, QT_IMAGE_HIGHPRI, QT_PHYS_HIGHQ
        put32   $s3, QT_IMAGE_DYN0, QT_INIT_DYN0
        put32   $s3, QT_IMAGE_DYN1, QT_INIT_DYN1
        put32   $s3, QT_IMAGE_CURRENT, QT_INIT_RDP_CURRENT
        put32   $s3, QT_IMAGE_SENTINEL, QT_INIT_RDP_SENTINEL
        put32   $s3, QT_IMAGE_RDRAM_PTR, QT_PHYS_QUEUE
        /* patch the overlay data copy: header +4 saved-state scratch, +8 text address, +12 text
           length minus one and command base; saved state: the SyncFull state and syncpoint addresses */
        li      $s3, QT_UNCACHED + QT_PHYS_OVL_DATA
        put32   $s3, 0x004, QT_PHYS_OVL_SAVE
        put32   $s3, 0x008, QT_PHYS_OVL_TEXT
        put32   $s3, 0x00C, QT_OVL_HEADER_W3
        put32   $s3, QT_OVL_STATE_ADDR_OFF, QT_PHYS_SFSTATE
        put32   $s3, QT_OVL_SYNCPT_ADDR_OFF, QT_PHYS_SYNCPOINT
        /* dummy header, 16 bytes: state_size 7, state address, then zeros */
        li      $s3, QT_UNCACHED + QT_PHYS_HEADER
        put32   $s3, 0x000, 0x00000007
        put32   $s3, 0x004, QT_PHYS_DUMMY
        sw      $zero, 0x008($s3)
        sw      $zero, 0x00C($s3)

        /* step 3: halt the RSP, SP_PC 0, then the four DMA transfers (IMEM text, DMEM data, state,
           header); start; wait for the idle PC */
        li      $t0, QT_ST_HALT_RSP
        sw      $t0, 0x10($s0)
        wait_status 0x1, 0x1, QT_WAIT_DMA
        check_timeout QT_TO_BOOT_HALT
        li      $t1, QT_SP_PC_REG
        sw      $zero, 0($t1)
        dma_in  0x1000, QT_PHYS_TEXT, QT_TEXT_LEN_M1
        check_timeout QT_TO_BOOT_DMA
        dma_in  0x0000, QT_PHYS_DATA, QT_DATA_LEN_M1
        check_timeout QT_TO_BOOT_DMA
        dma_in  0x0008, QT_PHYS_STATE, QT_STATE_LEN_M1
        check_timeout QT_TO_BOOT_DMA
        dma_in  0x0200, QT_PHYS_HEADER, QT_HEADER_LEN_M1
        check_timeout QT_TO_BOOT_DMA
        /* start: clear SIG0-4 and SIG7, set SIG5 and SIG6; SP_PC 0; clear halt and broke */
        li      $t0, QT_ST_SETUP
        sw      $t0, 0x10($s0)
        li      $t1, QT_SP_PC_REG
        sw      $zero, 0($t1)
        li      $t0, QT_ST_START
        sw      $t0, 0x10($s0)
        wait_halt_pc QT_SYM_WAKEUP, QT_WAIT_BOOT
        check_timeout QT_TO_BOOT_IDLE
        /* boot idle observation */
        lw      $t0, 0x10($s0)
        sw      $t0, R_BOOT_STATUS($s1)
        li      $t1, QT_SP_PC_REG
        lw      $t0, 0($t1)
        andi    $t0, $t0, 0xFFF
        sw      $t0, R_BOOT_PC($s1)

        /* step 4: the batch (the first command's word 0 written last): one-cycle mode, the RGBA16
           target, the exclusive-bounds scissor, the fill-cycle clear, one-cycle mode again, the
           combiner and primitive colour, the three vertices, the triangle, SyncFull, syncpoint */
        syncpoint QT_SYNCPOINT_ID
        qfirst_w1 QT_Q_SOM1_W1
        qcmd    CIMG
        qcmd    SCISSOREX
        qcmd    SOMFILL
        qcmd    SCISSOR
        qcmd    FILLCOLOR
        qcmd    CLEAR
        qcmd    SOM2
        qcmd    COMBINE
        qcmd    PRIM
        qtridata QT_TRI_SLOT1, QT_Q_TD1_XY
.ifdef QTRI_WRONG_VERTEX
        qtridata QT_TRI_SLOT2, QT_Q_TD2_XY_WRONG
.else
        qtridata QT_TRI_SLOT2, QT_Q_TD2_XY
.endif
        qtridata QT_TRI_SLOT3, QT_Q_TD3_XY
        qtri
        qcmd    SYNCFULL
        qtws
        qfirst_w0 QT_Q_SOM1_W0

        /* step 5: flush, waits and the observations of the SyncFull */
        batch_end

        /* step 6: done */
        put32   $s1, R_DONE, QT_DONE_MAGIC
finish:
        .globl  t64_qtri_completion
t64_qtri_completion:
        break
        nop
1:      b       1b
        nop

/* ---- the embedded pinned segments ------------------------------------------------------------ */

        .section .rodata
        .balign 8
qt_kernel_text:
        .incbin "rsp_queue.text.bin"
        .balign 8
qt_kernel_data:
        .incbin "rsp_queue.data.bin"
.set qt_kernel_data_state, qt_kernel_data + QT_IMAGE_BASE
        .balign 8
qt_overlay_data:                        /* the rdpq data past the kernel prefix: 584 bytes */
        .incbin "rsp_rdpq.data.bin", QT_KERNEL_DATA_BYTES, QT_OVL_DATA_BYTES
        .balign 8
qt_overlay_text:                        /* the rdpq text past the kernel prefix: 3120 bytes */
        .incbin "rsp_rdpq.text.bin", QT_KERNEL_TEXT_BYTES, QT_OVL_TEXT_BYTES
