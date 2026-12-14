/*
 * Dual mode: switch the left half between its two images (docs/dual-mode.md).
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/sys/reboot.h>
#include <zephyr/logging/log.h>

#include "layout.h"
#include "role.h"

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define GPREGRET2 (*(volatile uint32_t *)ZEN_DUAL_GPREGRET2_ADDR)

static uint8_t target_role;

static void disconnect_one(struct bt_conn *conn, void *data) {
    struct bt_conn_info info;

    if (bt_conn_get_info(conn, &info) == 0 && info.state == BT_CONN_STATE_CONNECTED) {
        bt_conn_disconnect(conn, BT_HCI_ERR_REMOTE_POWER_OFF);
    }
}

static void reboot_work_cb(struct k_work *work) {
    GPREGRET2 = target_role;
    sys_reboot(SYS_REBOOT_WARM);
}

static K_WORK_DELAYABLE_DEFINE(reboot_work, reboot_work_cb);

void zen_dual_reboot_into(uint8_t role) {
    target_role = role;
    LOG_WRN("Dual mode: rebooting into %s", role == ZEN_DUAL_ROLE_C ? "standalone" : "dongle mode");

    if (!IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)) {
        /* Leaving dongle mode: the reason code is the signal the dongle acts on */
        bt_conn_foreach(BT_CONN_TYPE_LE, disconnect_one, NULL);
    }

    /* Let LL_TERMINATE_IND go out; never block the caller (may be the BT RX thread) */
    k_work_reschedule(&reboot_work, K_MSEC(CONFIG_ZEN_DUAL_REBOOT_DELAY_MS));
}
