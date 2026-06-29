# Coding & Flashing a Bootloader on This Board — Step by Step

This is a practical guide to what we did on this board: building firmware,
flashing it over USB-C, and (the important concept) **why a plain LED-blink
program and "being recognized over USB" can't both happen unless the firmware
itself is a USB bootloader.**

---

## 0. The board we're working with

| Property | Value |
|---|---|
| Chip | STM32 **F407-class** (chip id `0x0413`) — *not* the F411 the repo targets |
| Flash | 1 MB @ `0x08000000` |
| RAM | 192 KB @ `0x20000000` |
| Crystal (HSE) | **8 MHz** |
| USB-C | wired to USB OTG FS (PA11 = D−, PA12 = D+) |
| Debug pins (SWD) | PA13 = SWDIO, PA14 = SWCLK |
| KEY pin | PA0 (pulled LOW on this board — see gotchas) |
| On-board LED | unknown pin → our blink toggles *every* GPIO so it lights regardless |

Memory layout the bootloader assumes:

```
0x08000000  ┌─────────────────────┐
            │   Bootloader (16 KB)│   <- must fit here
0x08004000  ├─────────────────────┤
            │   Application (app) │   <- your program lives here
            │        ...          │
            └─────────────────────┘
```

---

## 1. The key idea: LED blink vs. "recognized over USB"

This is the part that confused us for a long time, so read it carefully.

**Plugging a board into USB does NOT make it show up in `lsusb`.**
A USB cable carries *two* things: **power** and **data**. `lsusb` only lists
devices that talk on the **data** lines (this is called *enumerating*).
Something that only draws **power** (like a phone charger) never appears.

So whether the board appears over USB depends entirely on **what the firmware
does**, not on the cable:

| Firmware running on the chip | Talks USB? | Shows in `lsusb` while running? | Flashable over USB? |
|---|---|---|---|
| **LED blink** (just toggles GPIO pins) | ❌ no USB code | ❌ invisible | only via DFU (below) |
| **USB bootloader** (USB code + flash logic) | ✅ yes | ✅ **always** | ✅ directly |
| **Built-in DFU** (ST's ROM, entered with BOOT0) | ✅ yes | ✅ but only while held in DFU | ✅ |

### So why can't the LED blink and USB recognition happen "at the same time"?

Because the **blink program contains no USB code.** While it runs, the chip is
just wiggling pins — there is literally nothing for the computer to recognize.
The blink and "being seen over USB" feel mutually exclusive, but the real rule
is simpler:

> **A program is recognized over USB only if that program itself runs USB.**

The blink doesn't, so it's invisible. The **bootloader does** — and that's the
whole point of a bootloader: it is one piece of firmware that **both**
- speaks USB (so the PC sees it), **and**
- accepts new firmware over that USB link (so you can flash without a programmer).

That's how you get "recognized **and** flashable while running" — it all comes
from the *single* bootloader firmware. It's not "LED + bootloader at the same
time"; it's "use firmware that does USB." (A real bootloader can even blink an
LED *and* run USB together — they're not in conflict; the blink-only program
just had no USB in it.)

---

## 2. The two ways to put firmware on the board

### A) ST-Link (SWD) — needs the little programmer dongle
Wire 4 jumpers from the ST-Link to the board's SWD pads, then use `st-flash` or
`openocd`. Works even on a blank chip. Wires:

```
ST-Link        Board
 SWDIO  ──────► DIO
 SWCLK  ──────► CLK
 GND    ──────► GND
 RST    ──────► R / NRST   (recommended: lets you "connect under reset")
 3V3    ──────► 3V3        (ONLY if not powering from USB-C — never both)
```

### B) USB-C DFU — no programmer, just the cable (this is what we used)
Every STM32 has a **built-in ROM bootloader** that does USB DFU. You enter it
with the BOOT0 pin, and flash with `dfu-util`. This is the no-wires path.

---

## 3. Step by step: flash firmware over USB-C (DFU)

> Buttons on this board: **BO** = BOOT0, **NR** = reset.

1. **Enter DFU mode** (this is what makes the USB-C "recognized for flashing"):
   - Press and **hold BO**.
   - With BO held, **tap NR** once.
   - **Release BO**.

2. **Confirm the computer sees it:**
   ```bash
   dfu-util -l | grep df11
   ```
   You should see `0483:df11`. ✅ The USB-C is now recognized (in DFU mode).

3. **Flash your firmware — do this WHILE `df11` is showing (do NOT replug first):**
   ```bash
   dfu-util -a 0 -s 0x08000000:leave -D yourfirmware.bin
   ```
   `:leave` makes the chip start running the new firmware after writing.

4. **Done.** It's now running your program. (DFU disappears from `lsusb` —
   that's correct: the board is running your code now, not DFU.)

**The cycle to remember:** `BO+NR → see df11 → dfu-util ... -D file.bin → runs`.
You re-enter DFU (BO+NR) every time you want to flash. DFU is a *mode you enter
on demand*, not something always present.

---

## 4. Building firmware (bare-metal, no HAL)

Example: the blink that runs directly from reset (`App_BlinkBoot/`). Linked at
`0x08000000` so it needs no bootloader.

```bash
arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -Os -ffreestanding \
  -ffunction-sections -fdata-sections -T app.ld -nostdlib -Wl,--gc-sections \
  startup.c main.c -o blink.elf
arm-none-eabi-objcopy -O binary blink.elf blink.bin
```

Linker essentials (`app.ld`): `FLASH ORIGIN = 0x08000000`, `RAM ORIGIN =
0x20000000`, stack at top of RAM, and `.isr_vector` placed first so the reset
vector and initial stack pointer land at `0x08000000`.

To build firmware that lives *above* a bootloader instead, link it at
`0x08004000` and set `VTOR` to the new vector table address at startup.

---

## 5. Gotchas we hit (learn from these)

1. **Don't toggle PA13 / PA14 in firmware.** Those are the SWD debug pins. A
   blink that sets *all* pins as outputs will drive them and **lock out the
   ST-Link** until you reflash. Spare them (see `App_BlinkBoot/main.c`).

2. **Never connect two power sources.** If the USB-C powers the board, do **not**
   also connect the ST-Link's 3V3 wire. Pick one power source.

3. **The bootloader must fit in 16 KB** (the app starts at `0x08004000`). A GCC
   build of the WeAct bootloader is ~17–22 KB and spills past the 16 KB line; if
   you then flash an app it erases the bootloader's tail. Keep it < 16 KB or
   move the app boundary.

4. **PA0 traps.** The WeAct bootloader waits on the KEY pin (PA0) at startup and
   can jump to the system ISP on a long "press". On *this* board PA0 is pulled
   low, so those checks misfire. If you port the bootloader here, neutralise the
   PA0/KEY logic in `Core/Src/main.c`.

5. **Wrong crystal = no USB.** USB needs an exact 48 MHz clock. The stock image
   assumes a 25 MHz crystal; this board has **8 MHz**, so the PLL must use
   `PLLM = 8` (and set `HSE_VALUE = 8000000`). With the wrong value the USB
   peripheral runs at the wrong rate and the PC can't enumerate it
   (`dmesg` shows `device descriptor read … error -110`).

---

## 6. Current status & next step

What works on this board today:
- ✅ LED blink (flashed over USB-C via DFU).
- ✅ Flashing over USB-C with no wires (DFU: `BO+NR → dfu-util`).
- ❌ A custom **USB bootloader recognized while running** — even after fixing the
  8 MHz clock and the PA0 traps, its USB still won't enumerate, and we can't see
  *why* without looking inside the running chip.

**Next step to finish the bootloader:** use a real debugger over the ST-Link.

```bash
sudo apt update
sudo apt install -y git cmake make gcc-arm-none-eabi gdb-multiarch openocd stlink-tools
```

Then, with **DIO / CLK / GND / RST** wired solidly to the ST-Link (USB-C left in
for power), start OpenOCD and attach GDB to halt the bootloader and inspect the
clock and USB registers to find exactly where USB init dies:

```bash
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg
# in another terminal:
gdb-multiarch build/WeAct_HID_Bootloader_F4x1.elf -ex 'target remote :3333'
```

That gives the visibility needed to fix the last piece — a bootloader that is
both **recognized over USB-C and flashable while it runs**.
