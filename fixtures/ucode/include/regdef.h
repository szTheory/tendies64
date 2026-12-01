/* SPDX-License-Identifier: Apache-2.0
 * Original Tendies64 register-name header for the RSP microcode build.
 *
 * Maps each o32 register name to its dollar-register number (the classic 32-bit
 * MIPS convention: zero 0, AT 1, v0-v1 2-3, a0-a3 4-7, t0-t7 8-15, s0-s7 16-23,
 * t8-t9 24-25, k0-k1 26-27, gp 28, sp 29, s8 and fp 30, ra 31). The n32 numbering
 * differs for t0-t3 and a4-a7 and builds silently, so the register probe and the
 * text digests, not the data digests, are what catch a wrong header.
 */
#ifndef T64_UCODE_REGDEF_H
#define T64_UCODE_REGDEF_H

#define zero $0
#define AT $1
#define v0 $2
#define v1 $3
#define a0 $4
#define a1 $5
#define a2 $6
#define a3 $7
#define t0 $8
#define t1 $9
#define t2 $10
#define t3 $11
#define t4 $12
#define t5 $13
#define t6 $14
#define t7 $15
#define s0 $16
#define s1 $17
#define s2 $18
#define s3 $19
#define s4 $20
#define s5 $21
#define s6 $22
#define s7 $23
#define t8 $24
#define t9 $25
#define k0 $26
#define k1 $27
#define gp $28
#define sp $29
#define s8 $30
#define fp $30
#define ra $31

#endif
