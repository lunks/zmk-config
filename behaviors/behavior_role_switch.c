/*
 * Dual mode role switch key (docs/dual-mode.md). Event-source locality: in dongle
 * mode the dongle runs it on the left half that sent the key, like &bootloader.
 *
 * SPDX-License-Identifier: MIT
 */

#define DT_DRV_COMPAT zen_behavior_role_switch

#include <zephyr/device.h>
#include <zephyr/logging/log.h>

#include <drivers/behavior.h>
#include <zmk/behavior.h>

#include "../dual/layout.h"
#include "../dual/role.h"

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

static int on_role_switch_pressed(struct zmk_behavior_binding *binding,
                                  struct zmk_behavior_binding_event event) {
#if IS_ENABLED(CONFIG_ZEN_DUAL_MODE)
    zen_dual_reboot_into(IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL) ? ZEN_DUAL_ROLE_P
                                                                    : ZEN_DUAL_ROLE_C);
#else
    LOG_WRN("Role switch pressed on a build without dual mode; ignored");
#endif
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api behavior_role_switch_api = {
    .binding_pressed = on_role_switch_pressed,
    .locality = BEHAVIOR_LOCALITY_EVENT_SOURCE,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .get_parameter_metadata = zmk_behavior_get_empty_param_metadata,
#endif
};

#define ROLE_SWITCH_INST(n)                                                                        \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, NULL, POST_KERNEL,                                \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &behavior_role_switch_api);

DT_INST_FOREACH_STATUS_OKAY(ROLE_SWITCH_INST)

#endif
