#!/bin/sh
# Build the dual mode set locally (docs/dual-mode.md) and merge the left-half UF2.
# Needs the workspace at $WS (default ~/code/zmk-workspace, see its build.sh) with
# patches/zmk-dual-mode.patch applied to $WS/zmk. Output: $WS/out/dual/
set -eu
WS=${WS:-$HOME/code/zmk-workspace}
REPO=$(cd "$(dirname "$0")/.." && pwd)
cd "$WS"

if ! git -C zmk apply --reverse --check "$REPO/patches/zmk-dual-mode.patch" 2>/dev/null; then
    echo "apply the patch first: git -C $WS/zmk apply $REPO/patches/zmk-dual-mode.patch" >&2
    exit 1
fi

SNIPPET=zen-dual-p ./build.sh corneish_zen_left//zmk zen_left_dual_slot_p -- \
    -DCONFIG_ZMK_SPLIT=y -DCONFIG_ZMK_SPLIT_ROLE_CENTRAL=n -DCONFIG_CUSTOM_WIDGET_OUTPUT_STATUS=n \
    -DCONFIG_CUSTOM_WIDGET_LAYER_STATUS=n -DCONFIG_CUSTOM_WIDGET_PERIPHERAL_STATUS=y -DCONFIG_BT_CTLR_PHY_2M=y
SNIPPET=zen-dual-c ./build.sh corneish_zen_left//zmk zen_left_dual_slot_c -- \
    -DCONFIG_ZEN_SPLIT_AUTO_UNPAIR_ON_KEY_MISMATCH=y -DCONFIG_ZMK_SPLIT_BLE_PREF_LATENCY=99
./build.sh corneish_zen_right//zmk zen_right_dual -- \
    -DCONFIG_BT_CTLR_PHY_2M=y -DCONFIG_ZMK_SPLIT_BLE_PERIPHERAL_MULTI_CENTRAL=y -DCONFIG_BT_MAX_PAIRED=2
./build.sh nice_nano//zmk zen_dongle_dual zen_dongle -- -DCONFIG_ZMK_SPLIT_BLE_CENTRAL_HOLD_ON_LEAVE=y

docker run --rm -v "$REPO:/repo" zmkfirmware/zmk-build-arm:stable sh -c \
    'CC=/opt/zephyr-sdk-0.16.9/arm-zephyr-eabi/bin/arm-zephyr-eabi-gcc /repo/bootstub/build.sh /repo/bootstub/out'

mkdir -p out/dual
python3 -I "$REPO/scripts/merge-uf2.py" out/dual/zen_left_dual.uf2 "$REPO/bootstub/out/stub.bin" \
    out/zen_left_dual_slot_p/zen_left_dual_slot_p.uf2 out/zen_left_dual_slot_c/zen_left_dual_slot_c.uf2
cp out/zen_right_dual/zen_right_dual.uf2 out/zen_dongle_dual/zen_dongle_dual.uf2 out/dual/
ls -l out/dual
