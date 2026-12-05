/*
 * Copyright 2026 Tendies64 contributors
 * SPDX-License-Identifier: Apache-2.0
 * See the repository LICENSE.
 */

#include <debug.h>

_Noreturn void t64_phase16_completion_break(void);

static _Noreturn void t64_phase16_debug_init_failure(void)
{
    __asm__ volatile("break 11" ::: "memory");
    for (;;) {
        __asm__ volatile("nop");
    }
}

static _Noreturn void t64_phase16_assertion_failure(void)
{
    __asm__ volatile("break 12" ::: "memory");
    for (;;) {
        __asm__ volatile("nop");
    }
}

__asm__(
    ".section .text.t64_phase16_completion_break,\"ax\",@progbits\n"
    ".align 2\n"
    ".globl t64_phase16_completion_break\n"
    ".type t64_phase16_completion_break, @function\n"
    "t64_phase16_completion_break:\n"
    "break 13\n"
    "1: b 1b\n"
    "nop\n"
    ".size t64_phase16_completion_break, .-t64_phase16_completion_break\n"
    ".previous\n");

int main(void)
{
    if (!debug_init_emulog()) {
        t64_phase16_debug_init_failure();
    }

    volatile int lhs = 3;
    volatile int rhs = 7;
    const int product = lhs * rhs;
    if (product != 21) {
        t64_phase16_assertion_failure();
    }

    debugf("tendies64 libdragon %d\n", product);
    (void)fflush(stderr);
    t64_phase16_completion_break();
}
