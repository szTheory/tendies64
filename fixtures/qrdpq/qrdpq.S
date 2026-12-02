/* Authored MIPS III guest for the Phase 15 rdpq stream case (VID-09).
 *
 * Claim wording: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest
 *
 * The guest drives the pinned queue kernel and the pinned rdpq overlay (both embedded from the ignored
 * build directory with the assembler include-binary directive, never committed) by the protocol of
 * docs/spec/rdpq-stream-cases.md: it registers the overlay for command ids 0xC0 to 0xFF, queues the
 * two batches of the guest schedule written there and records what the CPU can observe into an RDRAM
 * results block (layout in qrdpq_layout.inc). The expectations (fixtures/qrdpq/qrdpq_checker.py, the
 * literal files fixtures/qrdpq/qrdpq.stream.json and qrdpq.expected.json and the cases document) were
 * committed before this file. Copy-and-adapt of the Phase 14 guest fixtures/qmix/qmix.S (which stays
 * unchanged): the bounded wait macros, the flush and the boot are the same. No upstream text is
 * reproduced; every constant is authored in the include, and no generated file is included (the
 * builder cross-checks the pinned offsets against nm and the built segments).
 * The guest never reads a value from the emulator to decide what to write and never writes a DPC
 * register: every wait is bounded, and a bound that runs out stores a distinct marker at R_TIMEOUT
 * and jumps to the completion break. It waits on the syncpoint signal, the kernel idle PC and MI DP
 * pending, never on DPC status bit 6.
 *
 * Variants by assembler symbol:
 *   (none)               the accepted ROM
 *   QRDPQ_WRONG_LITERAL  the batch 2 colour of SetFillColor32 differs (negative control); the schedule
 *                        is the same, so the comparison against the literal files must fail
 */
        .set mips3
        .set noreorder
        .set noat

        .include "qrdpq_layout.inc"

/* ---- macros (the first nine as in the Phase 14 guest, with the QR_ names) -------------------- */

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
        li      $t4, QR_UNCACHED + \phys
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
        li      $t4, QR_UNCACHED + \phys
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
        li      $t2, QR_WAIT_DMA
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
        li      $t1, QR_SP_PC_REG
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
        li      $t0, QR_ST_FLUSH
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

/* ---- macros added for the rdpq guest ----------------------------------------------------- */

/* poll MI_INTR until the DP bit is set (bounded, the wait_status form) */
        .macro wait_mi_dp count
        li      $t2, \count
1:      lw      $t0, 0x08($s5)
        andi    $t0, $t0, QR_MI_DP_BIT
        bnez    $t0, 2f
        addiu   $t2, $t2, -1
        bnez    $t2, 1b
        nop
2:
        .endm

/* queue words relative to the queue base $s2 at the running assembler offset QOFF.
   Within a batch the first command's word 0 is written last (qfirst_w1 ... qfirst_w0). */
        .set    QOFF, 0
        .set    QFIRST, 0

        .macro qcmd stem
        li      $t0, QR_Q_\stem\()_W1
        sw      $t0, QOFF+4($s2)
        li      $t0, QR_Q_\stem\()_W0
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

/* the 32-byte passthrough triangle: words 1 to 7, then word 0 */
        .macro qtri
        li      $t0, QR_Q_TRI_W1
        sw      $t0, QOFF+4($s2)
        li      $t0, QR_Q_TRI_W2
        sw      $t0, QOFF+8($s2)
        li      $t0, QR_Q_TRI_W3
        sw      $t0, QOFF+12($s2)
        li      $t0, QR_Q_TRI_W4
        sw      $t0, QOFF+16($s2)
        li      $t0, QR_Q_TRI_W5
        sw      $t0, QOFF+20($s2)
        li      $t0, QR_Q_TRI_W6
        sw      $t0, QOFF+24($s2)
        li      $t0, QR_Q_TRI_W7
        sw      $t0, QOFF+28($s2)
        li      $t0, QR_Q_TRI_W0
        sw      $t0, QOFF($s2)
        .set    QOFF, QOFF+32
        .endm

/* the Phase 13 syncpoint pair */
        .macro qtws
        li      $t0, QR_CMD_TWS_MASK
        sw      $t0, QOFF+4($s2)
        li      $t0, QR_CMD_TWS_SYNC
        sw      $t0, QOFF($s2)
        .set    QOFF, QOFF+8
        .endm

/* the syncpoint words the SyncFull handler reads: id, then the pad word */
        .macro syncpoint id
        li      $s3, QR_UNCACHED + QR_PHYS_SYNCPOINT
        put32   $s3, 0x000, \id
        put32   $s3, 0x004, QR_SYNCPOINT_PAD
        .endm

/* end of batch \k (0 or 1): flush; wait for the syncpoint, the idle PC and MI DP pending; record SP
   status and PC, MI DP, the four DPC registers; acknowledge DP and record MI DP again; copy the
   16 SyncFull state bytes; clear SIG1 and the syncpoint; record SP status */
        .macro batch_end k
        flush
        wait_status 0x200, 0x200, QR_WAIT_SYNC
        check_timeout QR_TO_SYNC + \k
        wait_halt_pc QR_SYM_WAKEUP, QR_WAIT_SYNC
        check_timeout QR_TO_IDLE + \k
        wait_mi_dp QR_WAIT_DP
        check_timeout QR_TO_DP + \k
        lw      $t0, 0x10($s0)
        sw      $t0, R_SF_BASE + R_SF_STRIDE * \k + R_SF_SP_STATUS($s1)
        li      $t1, QR_SP_PC_REG
        lw      $t0, 0($t1)
        andi    $t0, $t0, 0xFFF
        sw      $t0, R_SF_BASE + R_SF_STRIDE * \k + R_SF_SP_PC($s1)
        lw      $t0, 0x08($s5)
        andi    $t0, $t0, QR_MI_DP_BIT
        sw      $t0, R_SF_BASE + R_SF_STRIDE * \k + R_SF_MI_DP($s1)
        lw      $t0, 0x00($s4)
        sw      $t0, R_SF_BASE + R_SF_STRIDE * \k + R_SF_DPC_START($s1)
        lw      $t0, 0x04($s4)
        sw      $t0, R_SF_BASE + R_SF_STRIDE * \k + R_SF_DPC_END($s1)
        lw      $t0, 0x08($s4)
        sw      $t0, R_SF_BASE + R_SF_STRIDE * \k + R_SF_DPC_CURRENT($s1)
        lw      $t0, 0x0C($s4)
        sw      $t0, R_SF_BASE + R_SF_STRIDE * \k + R_SF_DPC_STATUS($s1)
        li      $t0, QR_MI_CLEAR_DP
        sw      $t0, 0x00($s5)
        lw      $t0, 0x08($s5)
        andi    $t0, $t0, QR_MI_DP_BIT
        sw      $t0, R_SF_BASE + R_SF_STRIDE * \k + R_SF_MI_DP_AFTER_ACK($s1)
        li      $t3, QR_UNCACHED + QR_PHYS_SFSTATE
        li      $t4, QR_UNCACHED + QR_PHYS_RESULTS + R_SF_BASE + R_SF_STRIDE * \k + R_SF_STATE
        li      $t5, 4
1:      lw      $t0, 0($t3)
        addiu   $t3, $t3, 4
        sw      $t0, 0($t4)
        addiu   $t5, $t5, -1
        bnez    $t5, 1b
        addiu   $t4, $t4, 4
        li      $t0, QR_ST_CLEAR_SIG1
        sw      $t0, 0x10($s0)
        li      $t0, QR_ST_CLEAR_SYNC
        sw      $t0, 0x10($s0)
        lw      $t0, 0x10($s0)
        sw      $t0, R_SF_BASE + R_SF_STRIDE * \k + R_SF_SP_STATUS_AFTER($s1)
        .endm

/* ---- program ------------------------------------------------------------------------------- */

        .section .text.start, "ax"
        .globl  _start
_start:
        li      $s0, QR_SP_REGS
        li      $s1, QR_UNCACHED + QR_PHYS_RESULTS
        li      $s2, QR_UNCACHED + QR_PHYS_QUEUE
        li      $s4, QR_DPC_REGS
        li      $s5, QR_MI_MODE

        /* step 1: clear the results block, the queues, the dummy state, the saved-state scratch, the
           SyncFull state target and the overlay data region (592 bytes) */
        fill_words QR_PHYS_RESULTS, QR_RESULTS_WORDS, 0
        fill_words QR_PHYS_QUEUE, QR_QUEUE_WORDS, 0
        fill_words QR_PHYS_HIGHQ, QR_HIGHQ_WORDS, 0
        fill_words QR_PHYS_DUMMY, 4, 0
        fill_words QR_PHYS_OVL_SAVE, (QR_OVL_STATE_SIZE_M1 + 1) / 4, 0
        fill_words QR_PHYS_SFSTATE, 4, 0
        fill_words QR_PHYS_OVL_DATA, QR_OVL_DATA_DMA_WORDS, 0
.ifdef QRDPQ_WRONG_LITERAL
        put32   $s1, R_VARIANT, QR_VARIANT_WRONG
.else
        put32   $s1, R_VARIANT, QR_VARIANT_MAIN
.endif
        /* the target's authored fill and guard words, the RDP buffer fill, the texels */
        fill_words QR_PHYS_TARGET, QR_TARGET_BYTES / 4, QR_TARGET_FILL
        li      $s3, QR_UNCACHED + QR_PHYS_TARGET
        put32   $s3, -4, QR_GUARD_BEFORE
        put32   $s3, QR_TARGET_BYTES, QR_GUARD_AFTER
        fill_words QR_PHYS_RDPBUF0, QR_RDPBUF_FILL_WORDS, QR_RDPBUF_FILL
        li      $s3, QR_UNCACHED + QR_PHYS_TEXELS
        put32   $s3, 0x000, QR_TEXEL_W0
        put32   $s3, 0x004, QR_TEXEL_W1
        put32   $s3, 0x008, QR_TEXEL_W2
        put32   $s3, 0x00C, QR_TEXEL_W3

        /* step 2: guest-image copies: kernel text, kernel data, state image, overlay data and text */
        copy_words qr_kernel_text, QR_PHYS_TEXT, QR_TEXT_WORDS
        copy_words qr_kernel_data, QR_PHYS_DATA, QR_DATA_WORDS
        copy_words qr_kernel_data_state, QR_PHYS_STATE, QR_STATE_WORDS
        copy_words qr_overlay_data, QR_PHYS_OVL_DATA, QR_OVL_DATA_WORDS
        copy_words qr_overlay_text, QR_PHYS_OVL_TEXT, QR_OVL_TEXT_WORDS
        /* patch the state image (image offset = DMEM offset - 0x008): the Phase 13 patches, the
           overlay table entry for index 1, the id map bytes for nibbles 0xC..0xF and the RDP buffer
           fields of the authored driver setup contract */
        li      $s3, QR_UNCACHED + QR_PHYS_STATE
        put32   $s3, QR_IMAGE_DUMMY, QR_PHYS_DUMMY
        put32   $s3, QR_IMAGE_TABLE_ID1, (QR_OVL_DATA_TOP << 24) | QR_PHYS_OVL_DATA
        put32   $s3, QR_IMAGE_IDMAP_CF, QR_IMAGE_IDMAP_CF_WORD
        put32   $s3, QR_IMAGE_LOWPRI, QR_PHYS_QUEUE
        put32   $s3, QR_IMAGE_HIGHPRI, QR_PHYS_HIGHQ
        put32   $s3, QR_IMAGE_DYN0, QR_INIT_DYN0
        put32   $s3, QR_IMAGE_DYN1, QR_INIT_DYN1
        put32   $s3, QR_IMAGE_CURRENT, QR_INIT_RDP_CURRENT
        put32   $s3, QR_IMAGE_SENTINEL, QR_INIT_RDP_SENTINEL
        put32   $s3, QR_IMAGE_RDRAM_PTR, QR_PHYS_QUEUE
        /* patch the overlay data copy: header +4 saved-state scratch, +8 text address, +12 text
           length minus one and command base; saved state: the SyncFull state and syncpoint addresses */
        li      $s3, QR_UNCACHED + QR_PHYS_OVL_DATA
        put32   $s3, 0x004, QR_PHYS_OVL_SAVE
        put32   $s3, 0x008, QR_PHYS_OVL_TEXT
        put32   $s3, 0x00C, QR_OVL_HEADER_W3
        put32   $s3, QR_OVL_STATE_ADDR_OFF, QR_PHYS_SFSTATE
        put32   $s3, QR_OVL_SYNCPT_ADDR_OFF, QR_PHYS_SYNCPOINT
        /* dummy header, 16 bytes: state_size 7, state address, then zeros */
        li      $s3, QR_UNCACHED + QR_PHYS_HEADER
        put32   $s3, 0x000, 0x00000007
        put32   $s3, 0x004, QR_PHYS_DUMMY
        sw      $zero, 0x008($s3)
        sw      $zero, 0x00C($s3)

        /* step 3: halt the RSP, SP_PC 0, then the four DMA transfers (IMEM text, DMEM data, state,
           header); start; wait for the idle PC */
        li      $t0, QR_ST_HALT_RSP
        sw      $t0, 0x10($s0)
        wait_status 0x1, 0x1, QR_WAIT_DMA
        check_timeout QR_TO_BOOT_HALT
        li      $t1, QR_SP_PC_REG
        sw      $zero, 0($t1)
        dma_in  0x1000, QR_PHYS_TEXT, QR_TEXT_LEN_M1
        check_timeout QR_TO_BOOT_DMA
        dma_in  0x0000, QR_PHYS_DATA, QR_DATA_LEN_M1
        check_timeout QR_TO_BOOT_DMA
        dma_in  0x0008, QR_PHYS_STATE, QR_STATE_LEN_M1
        check_timeout QR_TO_BOOT_DMA
        dma_in  0x0200, QR_PHYS_HEADER, QR_HEADER_LEN_M1
        check_timeout QR_TO_BOOT_DMA
        /* start: clear SIG0-4 and SIG7, set SIG5 and SIG6; SP_PC 0; clear halt and broke */
        li      $t0, QR_ST_SETUP
        sw      $t0, 0x10($s0)
        li      $t1, QR_SP_PC_REG
        sw      $zero, 0($t1)
        li      $t0, QR_ST_START
        sw      $t0, 0x10($s0)
        wait_halt_pc QR_SYM_WAKEUP, QR_WAIT_BOOT
        check_timeout QR_TO_BOOT_IDLE
        /* boot idle observation */
        lw      $t0, 0x10($s0)
        sw      $t0, R_BOOT_STATUS($s1)
        li      $t1, QR_SP_PC_REG
        lw      $t0, 0($t1)
        andi    $t0, $t0, 0xFFF
        sw      $t0, R_BOOT_PC($s1)

        /* step 4: batch 1 (the first command's word 0 written last) */
        syncpoint QR_SYNCPOINT_ID1
        qfirst_w1 QR_Q_SOM1_W1
        qcmd    DETACH
        qcmd    ZIMG
        qcmd    NOOP
        qcmd    CIMG
        qcmd    SCISSOREX
        qcmd    SYNCLOAD
        qcmd    SYNCPIPE
        qcmd    SYNCTILE
        qcmd    KEYGB
        qcmd    KEYR
        qcmd    CONVERT
        qcmd    PRIMDEPTH
        qcmd    TEXIMG
        qcmd    TILE0
        qcmd    TILE1
        qcmd    TILESIZE
        qcmd    LOADTILE
        qcmd    LOADBLOCK
        qcmd    LOADTLUT
        qcmd    FOG
        qcmd    BLEND
        qcmd    ENV
        qcmd    COMBINE
        qtri
        qcmd    SOM2
        qcmd    SCISSOR
        qcmd    FILLCOLOR
        qcmd    CLEAR
        qcmd    SYNCFULL
        qtws
        qfirst_w0 QR_Q_SOM1_W0

        /* step 5: flush, waits and the observations of SyncFull 1 */
        batch_end 0

        /* step 6: batch 2 (SetFillColor32, the exclusive-bounds rectangle, SyncFull, syncpoint) */
        syncpoint QR_SYNCPOINT_ID2
.ifdef QRDPQ_WRONG_LITERAL
        qfirst_w1 QR_Q_FILL32_WRONG_W1
.else
        qfirst_w1 QR_Q_FILL32_W1
.endif
        qcmd    RECTEX
        qcmd    SYNCFULL
        qtws
        qfirst_w0 QR_Q_FILL32_W0
        batch_end 1

        /* step 7: done */
        put32   $s1, R_DONE, QR_DONE_MAGIC
finish:
        .globl  t64_qrdpq_completion
t64_qrdpq_completion:
        break
        nop
1:      b       1b
        nop

/* ---- the embedded pinned segments ------------------------------------------------------------ */

        .section .rodata
        .balign 8
qr_kernel_text:
        .incbin "rsp_queue.text.bin"
        .balign 8
qr_kernel_data:
        .incbin "rsp_queue.data.bin"
.set qr_kernel_data_state, qr_kernel_data + QR_IMAGE_BASE
        .balign 8
qr_overlay_data:                        /* the rdpq data past the kernel prefix: 584 bytes */
        .incbin "rsp_rdpq.data.bin", QR_KERNEL_DATA_BYTES, QR_OVL_DATA_BYTES
        .balign 8
qr_overlay_text:                        /* the rdpq text past the kernel prefix: 3120 bytes */
        .incbin "rsp_rdpq.text.bin", QR_KERNEL_TEXT_BYTES, QR_OVL_TEXT_BYTES
