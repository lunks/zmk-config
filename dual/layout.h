/*
 * Dual mode flash layout and role flag, shared by the boot stub, the slot
 * overlays and the firmware. Keep in sync with snippets/zen-dual-{p,c}/slot_*.overlay.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#define ZEN_DUAL_STUB_ADDR 0x26000 /* 4 KB, where the UF2 bootloader jumps */
#define ZEN_DUAL_SLOT_P 0x27000    /* left half as split peripheral (dongle mode) */
#define ZEN_DUAL_SLOT_P_SIZE 0x5c000
#define ZEN_DUAL_SLOT_C 0x83000 /* left half as split central (standalone) */
#define ZEN_DUAL_SLOT_C_SIZE 0x69000
#define ZEN_DUAL_STORAGE_C 0xec000 /* 16 KB each */
#define ZEN_DUAL_STORAGE_P 0xf0000
#define ZEN_DUAL_FLASH_END 0xf4000 /* UF2 bootloader */

/*
 * NRF_POWER->GPREGRET2 (GPREGRET1 belongs to the Adafruit bootloader).
 * Survives soft reset and System OFF wake; cleared on power-on reset, so a
 * cold boot starts in P and falls back to C if no dongle answers.
 */
#define ZEN_DUAL_GPREGRET2_ADDR 0x40000520
#define ZEN_DUAL_ROLE_P 0xa5
#define ZEN_DUAL_ROLE_C 0xc5
