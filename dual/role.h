/* SPDX-License-Identifier: MIT */
#pragma once

#include <stdint.h>

/* Set the role flag and reboot into that image. Leaving P first tells the dongle
 * (disconnect reason REMOTE_POWER_OFF) so it releases the right half. */
void zen_dual_reboot_into(uint8_t role);
