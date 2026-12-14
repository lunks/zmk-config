/*
 * Dual mode boot stub for the Corne-ish Zen left half (nRF52840, Adafruit UF2 bootloader).
 *
 * Lives at 0x26000, where the bootloader starts the application. Reads the role flag
 * in GPREGRET2 and jumps to slot C (left half as split central) or slot P (split
 * peripheral, dongle mode). Unknown flag (e.g. power-on reset) = P; the P image falls
 * back to C itself if no dongle answers. The flag is left untouched so the role sticks
 * across sleep (System OFF wake) and soft resets.
 *
 * No Zephyr, no data/bss: only the vector table and this function. The target image
 * sets VTOR itself during Zephyr start-up; we set it too so a fault before that lands
 * in the target's handlers.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>

#include "../dual/layout.h"

#define RAM_START 0x20000000u
#define RAM_END 0x20040000u
#define SCB_VTOR (*(volatile uint32_t *)0xE000ED08u)
#define GPREGRET2 (*(volatile uint32_t *)ZEN_DUAL_GPREGRET2_ADDR)

void stub_reset(void);

__attribute__((section(".vectors"), used)) const uint32_t stub_vectors[2] = {
    RAM_END,
    (uint32_t)&stub_reset,
};

static void try_jump(uint32_t base, uint32_t size) {
    const uint32_t sp = ((const volatile uint32_t *)base)[0];
    const uint32_t pc = ((const volatile uint32_t *)base)[1];

    /* Erased flash reads 0xFFFFFFFF: refuse an empty or foreign slot */
    if (sp <= RAM_START || sp > RAM_END || (pc & ~1u) < base || (pc & ~1u) >= base + size) {
        return;
    }

    SCB_VTOR = base;
    __asm volatile("msr msp, %0\n"
                   "bx %1\n" ::"r"(sp),
                   "r"(pc));
}

__attribute__((noreturn)) void stub_reset(void) {
    if ((GPREGRET2 & 0xFF) == ZEN_DUAL_ROLE_C) {
        try_jump(ZEN_DUAL_SLOT_C, ZEN_DUAL_SLOT_C_SIZE);
    }
    try_jump(ZEN_DUAL_SLOT_P, ZEN_DUAL_SLOT_P_SIZE);
    /* P slot empty: still boot something */
    try_jump(ZEN_DUAL_SLOT_C, ZEN_DUAL_SLOT_C_SIZE);

    /* Nothing valid: double-tap reset still enters the bootloader */
    for (;;) {
        __asm volatile("wfe");
    }
}
