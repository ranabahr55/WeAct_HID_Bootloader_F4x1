#!/usr/bin/env bash
#
# flash_bootloader.sh - install the WeAct HID bootloader onto a BARE board
# (a core board that has no bootloader yet, so the HID flasher can't reach it).
#
# It writes bootloader.bin to 0x08000000. A bare STM32 can only be programmed
# two ways, so this script supports both:
#
#   1) DFU  - the STM32 built-in USB bootloader. No extra hardware.
#             Put the board in DFU mode first:
#               hold BOOT0 high, plug in USB / press reset, release BOOT0.
#             The board then shows up as USB ID 0483:df11. (default)
#
#   2) SWD  - via an ST-Link probe wired to SWDIO/SWCLK/GND/3V3.
#               ./flash_bootloader.sh --stlink
#
# After this succeeds, unplug, power the board normally, and it will appear as
# the HID bootloader - then you can flash apps with Cli/WeAct_HID_Flash-CLI.

set -euo pipefail
cd "$(dirname "$0")"

BIN="bootloader.bin"
ADDR="0x08000000"
MODE="dfu"

[[ "${1:-}" == "--stlink" ]] && MODE="stlink"

if [[ ! -f "$BIN" ]]; then
    echo "Building $BIN from the official hex ..."
    arm-none-eabi-objcopy -I ihex -O binary \
        MDK-ARM/WeAct_HID_Bootloader_F4x1/WeAct_HID_Bootloader_F4x1.hex "$BIN"
fi
echo "Bootloader image: $BIN ($(stat -c%s "$BIN") bytes) -> $ADDR"

case "$MODE" in
dfu)
    if ! command -v dfu-util >/dev/null; then
        echo "ERROR: dfu-util not installed. Run:  sudo apt install dfu-util"
        echo "       (or program over SWD instead:  ./flash_bootloader.sh --stlink)"
        exit 1
    fi
    echo "Looking for a board in DFU mode (0483:df11) ..."
    dfu-util -l | grep -q "0483:df11" || {
        echo "ERROR: no DFU device found."
        echo "       Hold BOOT0 high, press reset (or replug USB), release BOOT0, retry."
        exit 1
    }
    # -a 0 = internal flash, -s addr:leave = flash then jump to the new code
    dfu-util -a 0 -d 0483:df11 -s ${ADDR}:leave -D "$BIN"
    ;;
stlink)
    if ! command -v st-flash >/dev/null; then
        echo "ERROR: st-flash not installed. Run:  sudo apt install stlink-tools"
        exit 1
    fi
    st-flash --reset write "$BIN" "$ADDR"
    ;;
esac

echo
echo "Done. Power-cycle the board normally; it should enumerate as the HID"
echo "bootloader. Verify with:  ./Cli/WeAct_HID_Flash-CLI read"
