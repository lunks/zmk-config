# Dual mode: with or without the dongle, no reflash

Status: code written and builds locally (2026-12-14), not yet run on hardware. Same flashed firmware works with the dongle (both halves peripherals: the battery saving) and without it (left half is the central). Switch at runtime.

## Why this shape

- RMK's dongle keeps one half as split central ("On a split, only the central talks to the dongle"): no battery gain
- ZMK's role is compile-time (`CONFIG_ZMK_SPLIT_ROLE_CENTRAL`); one image with both roles = rewriting ZMK's split layer
- So the left half carries both existing builds and a boot stub picks one

## Flash layout (left half, `dual/layout.h`)

| Range | Size | What |
|---|---|---|
| 0x00000–0x26000 | 152 KB | MBR/SoftDevice area, untouched |
| 0x26000–0x27000 | 4 KB | boot stub (`bootstub/`) |
| 0x27000–0x83000 | 368 KB | slot P: left as split peripheral (snippet `zen-dual-p`) |
| 0x83000–0xEC000 | 420 KB | slot C: left as split central (snippet `zen-dual-c`) |
| 0xEC000–0xF0000 | 16 KB | storage C: bonds to right half + hosts |
| 0xF0000–0xF4000 | 16 KB | storage P: bond to the dongle |
| 0xF4000– | 48 KB | UF2 bootloader, untouched |

Measured on CI (2026-12-14, with display): central 398 KB, peripheral 345 KB. ~22 KB headroom each. No-display builds are ~165 KB smaller if it ever gets tight. Storage was 32 KB; 16 KB (4 NVS pages) is plenty for ≤6 bonds.

## Pieces

| Piece | Where | Runs on |
|---|---|---|
| Boot stub: `GPREGRET2 == 0xC5` → slot C, else slot P (fallback: the other slot) | `bootstub/stub.c` | left |
| Role key `&role` (NUM layer, left middle row, after `OUT_TOG`) | `behaviors/behavior_role_switch.c` | the half that pressed it (event-source, like `&bootloader`) |
| Reboot into the other image; leaving P disconnects with `REMOTE_POWER_OFF` (0x15) | `dual/role.c` | left |
| No dongle 5 s after boot, or gone 10 s → reboot into C | `dual/fallback.c` | left, slot P |
| Peripheral accepts 2 bonded centrals (`ZMK_SPLIT_BLE_PERIPHERAL_MULTI_CENTRAL`) | `patches/zmk-dual-mode.patch` | right |
| Dongle hold (`ZMK_SPLIT_BLE_CENTRAL_HOLD_ON_LEAVE`) | `patches/zmk-dual-mode.patch` | dongle |
| One UF2 from stub + both slots | `scripts/merge-uf2.py` | build |

- GPREGRET1 is the Adafruit bootloader's; GPREGRET2 is free. It survives soft reset and System OFF wake (ZMK deep sleep), so the role sticks across sleep. Power-on reset clears it → P → falls back to C within 5 s if no dongle
- In P there is no keymap on the left half (the dongle has it), so without a dongle the role key can't run: the fallback timer is the only way out of P
- Separate storage per slot: switching never needs `settings_reset`. Both slots share the FICR address; the dongle only connects to split-service adverts (slot C never sends them) and the right half never meets slot P

### Right half

ZMK's peripheral keeps one bond (`BT_MAX_PAIRED=1`) and sends directed adverts to it. With the patch and `BT_MAX_PAIRED=2`:
- fewer bonds than slots: open undirected adverts, so the second central can pair
- both slots used: undirected adverts limited to the two bonds by the filter accept list
- fast interval for 30 s, then slow (undirected adverts never time out by themselves)
- `BT_MAX_CONN=1`: one central at a time

### Dongle hold

Left in P switches to C (role key) → disconnects from the dongle with 0x15 → dongle drops the right half and ignores it until the left half reconnects (persisted in settings `ble_central/hold`). Right half then advertises and the left central takes it. Back to P: left reconnects to the dongle first, hold clears, dongle takes the right half once left-C is gone.

## Mode changes

| From → to | How | What happens |
|---|---|---|
| dongle → standalone | `&role` | left drops the dongle (0x15), reboots into C; dongle releases right; left C picks up right |
| dongle → standalone | dongle gone 10 s | left reboots into C. If the dongle still holds the right half (e.g. it came back in between), press `&role` twice |
| standalone → dongle | `&role` | left reboots into P, dongle takes left then right |
| cold boot (power switch, flat battery) | — | P; C after 5 s if no dongle |

No automatic standalone → dongle yet (idea: dongle beacon + scan on wake from sleep).

## Build

Local: `scripts/build-dual-local.sh` (workspace `~/code/zmk-workspace`, patch applied to its `zmk/`) → `~/code/zmk-workspace/out/dual/{zen_left_dual,zen_right_dual,zen_dongle_dual}.uf2`. CI: needs `config/west.yml` pointed at a ZMK fork carrying the patch, plus a merge job (not done).

## First flash (all three boards)

1. `settings_reset` on all three (old bonds are for the old layout)
2. Right: `zen_right_dual`. Dongle: `zen_dongle_dual`. Left: `zen_left_dual.uf2` (merged)
3. Pairing order: power the dongle + both halves → slot P pairs with the dongle, right pairs with the dongle. Then `&role` → slot C pairs with the right half (its 2nd bond) and with hosts as today

## To verify on hardware

- [ ] Stub boots both slots; display shows the right widgets per slot
- [ ] GPREGRET2 kept by the Adafruit bootloader across `sys_reboot` and sleep wake
- [ ] Merged UF2 accepted in one copy (blocks re-numbered, not concatenated)
- [ ] Right half reconnect time with undirected adverts vs today's directed
- [ ] Mac bonded to the left (slot C) doesn't try to connect to slot P
- [ ] Battery on the left in P vs the old `left_peripheral` build (should match)
