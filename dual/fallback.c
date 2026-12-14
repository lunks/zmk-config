/*
 * Dual mode, P image only: no dongle -> reboot into the standalone (central) image.
 *
 * A peripheral has no keymap, so without a dongle the role key can't run; this timer
 * is the only way out of P. Armed at boot (incl. wake from sleep) and on every
 * disconnect; cancelled while connected.
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <zephyr/logging/log.h>

#include <zmk/event_manager.h>
#include <zmk/events/split_peripheral_status_changed.h>

#include "layout.h"
#include "role.h"

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

static void fallback_cb(struct k_work *work) {
    LOG_WRN("Dual mode: no dongle, falling back to standalone");
    zen_dual_reboot_into(ZEN_DUAL_ROLE_C);
}

static K_WORK_DELAYABLE_DEFINE(fallback_work, fallback_cb);

static int fallback_listener(const zmk_event_t *eh) {
    const struct zmk_split_peripheral_status_changed *ev =
        as_zmk_split_peripheral_status_changed(eh);

    if (ev == NULL) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    if (ev->connected) {
        k_work_cancel_delayable(&fallback_work);
    } else {
        k_work_reschedule(&fallback_work, K_MSEC(CONFIG_ZEN_DUAL_FALLBACK_DISCONNECT_MS));
    }

    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(zen_dual_fallback, fallback_listener);
ZMK_SUBSCRIPTION(zen_dual_fallback, zmk_split_peripheral_status_changed);

static int fallback_init(void) {
    k_work_schedule(&fallback_work, K_MSEC(CONFIG_ZEN_DUAL_FALLBACK_BOOT_MS));
    return 0;
}

SYS_INIT(fallback_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
