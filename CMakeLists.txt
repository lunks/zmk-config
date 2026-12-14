if ((NOT CONFIG_ZMK_SPLIT) OR CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
  target_sources_ifdef(CONFIG_ZMK_BEHAVIOR_TRI_STATE app PRIVATE behaviors/behavior_tri_state.c)
endif()

target_sources_ifdef(CONFIG_ZEN_SPLIT_AUTO_UNPAIR_ON_KEY_MISMATCH app PRIVATE split/auto_unpair.c)
target_sources_ifdef(CONFIG_ZEN_SPLIT_BLE_IDLE_PARAMS app PRIVATE split/central_idle.c)

# Dual mode (docs/dual-mode.md). The behavior runs on whichever half sent the key, so
# it is built for every role; it is a no-op without ZEN_DUAL_MODE.
target_sources_ifdef(CONFIG_ZEN_BEHAVIOR_ROLE_SWITCH app PRIVATE behaviors/behavior_role_switch.c)
target_sources_ifdef(CONFIG_ZEN_DUAL_MODE app PRIVATE dual/role.c)
if (CONFIG_ZEN_DUAL_MODE AND NOT CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
  target_sources(app PRIVATE dual/fallback.c)
endif()
