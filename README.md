# CBM2 Keyboard

> 🇩🇪 **Deutsche Anleitung: [README.de.md](README.de.md)**

The **CBM2 Keyboard** lets you use a keyboard from the **CBM-II series** (Commodore 500/600/700, here
the US/ASCII version from a 610) on a **Commodore 64** – no custom kernal and no changes to the C64.
A Raspberry Pi Pico scans the keyboard and sends the keys to a
[Pico64 Keyboard](https://github.com/do2mad/pico64-keyboard) adapter inside the C64 – by **cable** or
**Bluetooth**. On a computer it also works as a **USB keyboard** (MiSTer, PC, Mac).
With another firmware the same PCB also takes an **original C64 keyboard** (see below).

```
CBM-II keyboard ──22 lines──> Pico ──cable (4-pin) or Bluetooth──> Pico64 Keyboard in the C64
                                └────────────USB─────────────────> MiSTer / PC / Mac
```

![CBM2 Keyboard with Pico 2 W and battery](hardware/images/pico2w-battery.jpg)

## Two variants

| | **Pico 2 W** (RP2350) | **RP2040** (YD-RP2040 or Pico 1) |
|---|---|---|
| Link to the C64 | cable **or** Bluetooth | cable only |
| USB keyboard | yes | yes |
| Battery | yes, with voltage readout | possible; voltage only with a divider on GP26 |
| Firmware | `cbm2-keyboard_pico2w_v…uf2` | `cbm2-keyboard_rp2040_v…uf2` |

Both variants use the same black PCB. The firmware does not detect the board by itself – please pick
the matching file. The Pico simply refuses a file for the wrong chip.

![RP2040 variant at the CBM-II keyboard](hardware/images/rp2040-keyboard.jpg)

**The Pico64 needs firmware 0.13.1 or newer** – the fast cable link needs at least Pico64 0.13.1 and
CBM2 0.4.2.

## Connecting

### Cable to the Pico64 (recommended)

JST-XH 4-pin, wired 1:1:

| Pin | Function |
|---|---|
| 1 | Data (CBM2 GP28 → 330 Ω → Pico64 GP17) |
| 2 | Cable detect (GP22, tied to GND in the cable) |
| 3 | Power (Pico64 VSYS → 1N5817 → VSYS) |
| 4 | GND |

With the cable plugged in, Bluetooth is off and power comes from the C64. Latency is about 3–5 ms –
games like Frogger play just like with the original keyboard.

### Bluetooth (Pico 2 W only)

Without the cable the Pico 2 W connects via Bluetooth to **its** Pico64 (or BT-64 / Blue-64) – no PIN,
no app. After a minute without success it scans more slowly to save power.

**Coupling (from 0.5.0, up to 4 Pico64 from CBM2 0.5.4 / C64 Keyboard 0.2.4):** the keyboard remembers
**up to 4 Pico64** and only connects to those – at any distance, even with other Pico64 in the room.
With several of them on it takes the strongest signal.

1. **Hold C= + CTRL while switching on** (a new keyboard couples by itself on the first start). The new
   Pico64 is **added**, the coupled ones stay; with 4 it replaces the one not used longest.
2. Hold the keyboard **10–40 cm from the C64** you want (closer with the case closed). The LED flashes
   fast while searching. Only a Pico64 close by is taken, the strongest one wins.
3. Coupled: the keyboard types e.g. `gekoppelt 3f2a cbm2 v0.5.0 akku 3.92v 80%` on the C64 – the last
   digits of the Pico64's address, firmware and power supply.

This prevents mix-ups but is no lock: the app or other devices can still connect to the Pico64.

**Switching to another C64 (from 0.5.4 / 0.2.4):** **hold C= alone 1.5 s, then + / −** = next / previous
coupled C64 that is on (+ and − do not reach the C64 then; those switched off are skipped). Press
another key within the 1.5 s and C= stays a normal C= (e.g. C= + SHIFT for the character set). The
same combination as on Sven's keyboard (C64 Keyboard Pico 0.2.16). Forget a coupled Pico64: settings
page "C64 & profiles" or `!cf1` … `!cf4`.

### USB

On a computer the Pico shows up as a **USB keyboard** with a console – but only while there is no link
to the C64. Choose the output for the target system (it is saved):

| Keys | Output |
|---|---|
| CE + F1 | MiSTer (CE alone = F11, the OSD menu) |
| CE + F3 | PC, German layout |
| CE + F5 | PC, US layout |
| CE + F7 | Mac, German layout |
| CE + F8 | Mac, US layout |

### Battery

A LiPo cell (e.g. 650 mAh) via the **4056 + DW01** charger module: cell to B+/B−, **OUT+** through the
switch jumper and a 1N5817 to VSYS, **GND to OUT−** (not B−). Match the charge current to the cell with
R3 (for 650 mAh use 2.4 kΩ instead of 1.2 kΩ). Charging is done through the module's USB-C socket.

## LED

| LED | Meaning |
|---|---|
| short flash every second | looking for a connection |
| fast flashing | coupling: hold the keyboard close to the C64 |
| short flash every 4 seconds | connected (cable or Bluetooth) |

## Version and battery: C= + F10

**C= + F10** types version and power supply on the screen, for example:

| Situation | Text |
|---|---|
| Pico 2 W on battery | `cbm2 v0.4.4 akku 3.92v 80%` |
| Pico 2 W on USB / cable | `cbm2 v0.4.4 usb 4.78v` / `cbm2 v0.4.4 kabel 4.70v` |
| RP2040 on cable | `cbm2 v0.4.4 rp2040 kabel` |
| RP2040 with divider on battery | `cbm2 v0.4.4 rp2040 akku 3.92v 80%` |
| RP2040 without divider | `cbm2 v0.4.4 rp2040` |

(`akku` = battery, `kabel` = cable.)

## Key mapping

Keys are translated **by character** – you get what is printed on the keycap.

| CBM-II | C64 |
|---|---|
| Letters | letters, with SHIFT graphics characters |
| 1–0 with SHIFT | ! @ # $ % ↑ & * ( ) as printed |
| ; : ' " , < . > / ? = + - [ ] | as printed |
| ← / £ | ←, with SHIFT £ |
| π | π |
| F1–F8 | F1–F8 (F2 = SHIFT + F1 etc.) |
| F9, F10 | play their recorded macro (from 0.5.2, see below) |
| CTRL + F1–F10 | macros (from 0.5.2, see below) |
| C= + F10 | version and power supply |
| Cursor keys | CRSR |
| CLR/HOME, INS/DEL, RUN/STOP | same |
| OFF/RVS | RVS ON (CTRL + 9), with SHIFT RVS OFF (CTRL + 0) |
| NORM/GRAPH | switch character set (SHIFT + C=) |
| ESC | ← |
| RETURN, ENTER | RETURN |
| Keypad | digits and + - * / . ?, 00 types two zeros |
| CE | **RESTORE** |
| CTRL / C= + digit | digit stays a digit (colours, RVS) |
| SHIFT, SHIFT LOCK, CTRL, C= | same |

## Macros on the F keys (from 0.5.2, C64 Keyboard from 0.2.2)

**CTRL + F1 … F10** (C64 keyboard: F1 … F8, F2 / F4 / F6 / F8 with SHIFT) each hold a recorded macro of up
to 500 key presses – including RETURN, cursor keys, colours and graphics characters.

| Keys | Effect |
|---|---|
| CTRL + F key, short | play the macro |
| CTRL + F key, held 2 s | record: after releasing, `f1 aufnahme jetzt, ende: ctrl+f1` ("recording now, end: …") appears, then type. The LED flashes fast. |
| CTRL + F key while recording | end the recording and store it |
| F9 / F10 alone (CBM-II only) | play the macro |

The macros are stored in the keyboard: they work at every C64 and also as USB keyboard on the MiSTer / PC,
and a firmware update keeps them. On a computer they can be typed in and changed at
[1mhz.de/Pico64/konsole.html](https://1mhz.de/Pico64/konsole.html). F9 and F10 are no longer preset;
`!m9 load"*",8,1|` and `!m10 run|` bring the old texts back.

When playing, SHIFT (CTRL, C=) goes down 25 ms before the key and up again after it, like typing by hand
(from 0.5.4 / 0.2.4 – before, the C64U sometimes got "lo" instead of "lO").

**F-key sets (from 0.5.4 / 0.2.4):** there are **3 sets** of macros, e.g. for BASIC, assembler and
games; the ones you had are set 1. **Hold C= alone 1.5 s, then 1 / 2 / 3** chooses the set – the
keyboard types e.g. `f-satz 2 turbo ass` on the C64 as confirmation. **Every coupled C64 and the cable
keep their own set.** Names, choice and backup of all sets: settings page or console (`!ms`, `!ms2`,
`!mn2 <name>`).

## Reset and kernal switching on the C64

This is done by the Pico64 (from 0.15.1, wired and switched on there), the keyboard triggers it.
**CE** is the RESTORE key of the CBM-II keyboard:

| CBM-II keyboard | C64 keyboard | Effect |
|---|---|---|
| CE + 1 … 8 | RESTORE + 1 … 8 | choose a kernal |
| hold CE 2 s | hold RESTORE 2 s | reset |
| hold CE 4 s | hold RESTORE 4 s | hard reset |
| CTRL + C= + F5 | CTRL + C= + F5 | kernal function of the Pico64 on / off |
| CTRL + C= + F3 | CTRL + C= + F3 | type the state of the Pico64 on the screen |

## Also for the C64 keyboard: C64 Keyboard

The same PCB also takes an **original C64 keyboard** – no modification, just another firmware
(`c64-keyboard_pico2w_v….uf2` or `c64-keyboard_rp2040_v….uf2`). This turns the C64 keyboard into a
wireless keyboard for a Pico64 in another C64, by cable or Bluetooth, or into a USB keyboard.

- **Plug:** put the 20-pin C64 plug **turned round** onto the end of J1 – C64 pin 1 on J1 pin 23,
  the key position (C64 pin 2) on the key position J1 pin 22. J1 pins 1–3 stay free.
- **Same as the CBM2 Keyboard:** cable or Bluetooth to the Pico64, USB keyboard, battery, power saving, LED,
  macros on CTRL + F1 … F8.
- **USB output** chosen with **RESTORE + F1 / F3 / F5 / F7 / F8** (MiSTer, PC German, PC US,
  Mac German, Mac US), RESTORE alone = F11 on the MiSTer.
- **CTRL + C= + F1** types version and power supply, e.g. `c64kb v0.2.2 akku 3.92v 80%` – the cursor then
  stands at the start of the next line (from 0.2.1).
- Keys are passed on 1:1 – like on a real C64, letters do not repeat by themselves;
  `POKE 650,128` turns on repeat for all keys.
- Pin 4 of the C64 plug (+5 V) is not used. Backlit replacement keyboards that need 5 V there
  for their LEDs stay dark.

| C64 plug | J1 | Pico |
|---|---|---|
| 1 GND | 23 | GP21 (driven low) |
| 3 RESTORE | 21 | GP20 |
| 4 +5 V | 20 | GP19 (not used) |
| 13, 19, 18, 17, 16, 15, 14, 20 (PA0–PA7) | 11, 5, 6, 7, 8, 9, 10, 4 | GP10, GP4, GP5, GP6, GP7, GP8, GP9, GP3 |
| 12, 11, 10, 5, 8, 7, 6, 9 (PB0–PB7) | 12, 13, 14, 19, 16, 17, 18, 15 | GP11, GP12, GP13, GP18, GP15, GP16, GP17, GP14 |

Tested: Pico 2 W by Bluetooth and by cable, YD-RP2040 by cable.

| | | |
|---|---|---|
| ![C64 keyboard with Pico 2 W](hardware/images/c64kb-pico2w.jpg) | ![C64 keyboard with YD-RP2040](hardware/images/c64kb-rp2040.jpg) | ![J1 pins 1–3 free](hardware/images/c64kb-free-pins.jpg) |
| with Pico 2 W and battery | with YD-RP2040 and battery | J1 pins 1–3 stay free |

## Installing the firmware

Easiest on the [flash page](https://1mhz.de/Pico64/) – directly from Chrome or Edge. Or download the
matching UF2 file from the [latest release](https://github.com/do2mad/cbm2-keyboard/releases/latest),
put the Pico into bootloader mode and drag the file onto the drive.

- **Pico 2 W:** hold BOOTSEL and plug in USB.
- **YD-RP2040:** hold BOOT and briefly press RST (or hold BOOT and plug in USB).

The Pico can stay installed; the C64 should be switched off.

## For builders: Pico pins

| Pico | Function |
|---|---|
| GP0–GP5 | keyboard rows C0–C5 |
| GP6–GP13 | keyboard columns R7 … R0 |
| GP14–GP21 | keyboard columns R15 … R8 |
| GP22 | cable detect (tied to GND in the cable) |
| GP28 | data to the Pico64 (through 330 Ω to its GP17) |
| GP26 | RP2040 only: divider Vin – 100 kΩ – GP26 – 100 kΩ – GND (optional) |
| VSYS / Vin | 5 V from cable or battery, each through a 1N5817 |

The keyboard has a 23-position connector (2.54 mm, 22 contacts used, one key position).

**PCB:** Gerber files, parts list and photos in [hardware/](hardware/).

## Settings in the browser and console

**Easiest (from 0.5.2 / C64 Keyboard 0.2.2):** [1mhz.de/Pico64/konsole.html](https://1mhz.de/Pico64/konsole.html)
– plug the keyboard in via USB, “Connect” (Chrome / Edge). Macros, USB output, link and status by clicking,
plus the console with an explained command list.

Or with a terminal (115200 baud):

| Command | Effect |
|---|---|
| `!s`, `!v` | status, voltage |
| `d` | key log on / off |
| `!r`, `!c` | search Bluetooth again, couple one more Pico64 |
| `!cn`, `!cp`, `!cf1` … `!cf4` | next / previous coupled C64, forget the Pico64 on that place |
| `!u`, `!u0` … `!u4` | show, choose the USB output |
| `!m` | show all macros |
| `!m1 <text>`, `!m1-` | set macro F1 (`\|` = RETURN), empty it |
| `!mr1`, `!mp1` | record, play macro F1 |
| `!ms`, `!ms2`, `!mn2 <name>` | show the F-key sets, choose set 2, name set 2 |
| `!?` | all settings as data lines (for the browser page) |

## Building the firmware

Raspberry Pi Pico SDK 2.2.0 (with the submodules `cyw43-driver`, `btstack`, `tinyusb`), CMake, Arm GNU toolchain:

```sh
cd firmware
cmake -S . -B build -DPICO_SDK_PATH=/path/to/pico-sdk                          # Pico 2 W
cmake --build build                    # -> build/cbm2_keyboard.uf2
cmake -S . -B build-rp2040 -DPICO_BOARD=pico -DPICO_SDK_PATH=/path/to/pico-sdk  # RP2040
cmake --build build-rp2040
```

For the C64 keyboard add `-DKEYBOARD=c64` (gives `c64_keyboard.uf2`).

USB ID: for now the pid.codes test ID `1209:0001`.

## Forum

Questions, photos, experiences: the thread on the retro forum
[1mhz.de – Pico64-Keyboard, SPL BT-64 oder Blue-64 Tastaturadapter](https://1mhz.de/forum/thread/8761-pico64-keyboard-spl-bt-64-oder-blue-64-tastaturadapter/)
(German, English posts welcome). Bug reports and wishes also as GitHub issues.

## Licence

- Firmware © 2026 Martin Oswald – [1mhz.de](https://1mhz.de), [MIT License](LICENSE)
- Hardware (PCB) © 2026 Martin Oswald, [CC BY-NC-SA 4.0](LICENSE-HARDWARE.md) – non-commercial
- Uses the Raspberry Pi Pico SDK, TinyUSB, BTstack and the CYW43 driver – see [NOTICE](NOTICE)

Changes: [CHANGELOG.md](CHANGELOG.md)

Commodore is a trademark of its respective owners. This project is not affiliated with them or
with Raspberry Pi Ltd.
