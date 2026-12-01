/* SPDX-License-Identifier: Apache-2.0
 * Original Tendies64 o32 register probe. Stores every o32 register name (and fp) with base
 * register zero and offset zero, so each assembled word is 0xAC000000 plus the register number
 * shifted left by 16. The expected words are hand-written in regcheck.expected. Preprocessed
 * with the same flags and the same authored header as the microcode, then assembled with the
 * same assembler flags; only the text bytes are compared.
 */
#include <regdef.h>

    .set noreorder
    .set noat
    .text

    sw zero, 0(zero)
    sw AT, 0(zero)
    sw v0, 0(zero)
    sw v1, 0(zero)
    sw a0, 0(zero)
    sw a1, 0(zero)
    sw a2, 0(zero)
    sw a3, 0(zero)
    sw t0, 0(zero)
    sw t1, 0(zero)
    sw t2, 0(zero)
    sw t3, 0(zero)
    sw t4, 0(zero)
    sw t5, 0(zero)
    sw t6, 0(zero)
    sw t7, 0(zero)
    sw s0, 0(zero)
    sw s1, 0(zero)
    sw s2, 0(zero)
    sw s3, 0(zero)
    sw s4, 0(zero)
    sw s5, 0(zero)
    sw s6, 0(zero)
    sw s7, 0(zero)
    sw t8, 0(zero)
    sw t9, 0(zero)
    sw k0, 0(zero)
    sw k1, 0(zero)
    sw gp, 0(zero)
    sw sp, 0(zero)
    sw s8, 0(zero)
    sw ra, 0(zero)
    sw fp, 0(zero)
