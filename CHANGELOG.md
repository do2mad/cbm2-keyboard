# Änderungen / Changelog

CBM2 Keyboard. Neueste Version zuerst.

## v0.8.0 – 2026-12-16

### Deutsch

- **Bis zu 4 Pico64 gekoppelt** (CBM2 0.5.4, C64 Keyboard 0.2.4, nur Pico 2 W): C= + CTRL beim Einschalten koppelt einen weiteren **dazu**, die anderen bleiben (bei 4 wird der am längsten nicht benutzte ersetzt). Sind mehrere an, nimmt die Tastatur den mit dem stärksten Signal. Die bisherige Kopplung bleibt erhalten.
- **Zu einem anderen C64 wechseln:** C= allein 1,5 s halten, dann + / − = nächster / voriger gekoppelter C64, der an ist. + und − gehen dabei nicht an den C64.
- Konsole: `!c` koppelt jetzt dazu (statt zu vergessen), neu `!cn`, `!cp`, `!cf1` … `!cf4`. Einstellungsseite: Bereich „C64 & Profile“.
- **Sicherung auf der Einstellungsseite:** alles, nur F-Tasten oder nur Kernal-Namen als Datei sichern und zurückladen – auch auf ein anderes Gerät, Kernal-Namen in eine wählbare Liste 1–3. Dafür nimmt die Konsole lange Texte stückweise an (`!m<n>+<text>`) und versteht aufgenommene Tasten wie `{CTRL+3}`.
- **F-Tasten-Sätze:** 3 Sätze Makros, C= allein 1,5 s halten, dann 1 / 2 / 3; jeder gekoppelte C64 und das Kabel merken sich ihren Satz (auch RP2040). Bestätigung wird auf den C64 getippt, z. B. `f-satz 2 turbo ass`. Konsole `!ms`, `!ms<n>`, `!mn<n> <name>`.
- **SHIFT kommt nicht mehr abhanden:** beim Abspielen geht SHIFT (CTRL, C=) 25 ms vor der Taste runter und danach hoch. Vorher kam am C64U ab und zu „lo“ statt „lO“ oder „2“ statt „\"“ an.
- Mit zwei Tastaturen und zwei C64 mit Pico64 nebeneinander getestet.
- RP2040-Varianten (nur Kabel): F-Tasten-Sätze, Sicherung und SHIFT-Vorlauf wie oben.

### English

- **Up to 4 coupled Pico64** (CBM2 0.5.4, C64 Keyboard 0.2.4, Pico 2 W only): C= + CTRL while switching on couples one **more**, the others stay (with 4 the one not used longest is replaced). With several on, the keyboard takes the strongest signal. The existing coupling is kept.
- **Switching to another C64:** hold C= alone 1.5 s, then + / − = next / previous coupled C64 that is on. + and − do not reach the C64 then.
- Console: `!c` now couples one more (instead of forgetting), new `!cn`, `!cp`, `!cf1` … `!cf4`. Settings page: section "C64 & profiles".
- **Backup on the settings page:** save everything, only the F keys or only the kernal names as a file and load it back – also onto another device, kernal names into a list 1–3 of your choice. For this the console takes long texts in pieces (`!m<n>+<text>`) and reads recorded keys like `{CTRL+3}`.
- **F-key sets:** 3 sets of macros, hold C= alone 1.5 s, then 1 / 2 / 3; every coupled C64 and the cable keep their own set (RP2040 too). The confirmation is typed on the C64, e.g. `f-satz 2 turbo ass`. Console `!ms`, `!ms<n>`, `!mn<n> <name>`.
- **SHIFT no longer gets lost:** when playing, SHIFT (CTRL, C=) goes down 25 ms before the key and up after it. Before, the C64U sometimes got "lo" instead of "lO" or "2" instead of "\"".
- Tested with two keyboards and two C64 with a Pico64 side by side.
- RP2040 variants (cable only): F-key sets, backup and SHIFT lead as above.

## v0.7.0 – 2026-12-11

### Deutsch

- **Makros auf den F-Tasten** (CBM2 0.5.2: CTRL + F1 … F10, C64 Keyboard 0.2.2: CTRL + F1 … F8): kurz = abspielen, 2 s halten = aufnehmen, CTRL + F-Taste = Ende. Bis 500 Tastendrücke je Taste, gespeichert in der Tastatur, auch am USB nutzbar.
- **CBM2: F9 und F10 sind nicht mehr vorbelegt**, sondern frei für eigene Makros (auch ohne CTRL). In 0.5.1 tippte F9 `LOAD,8,1` statt `LOAD"*",8,1`.
- **Einstellungen im Browser:** [1mhz.de/Pico64/konsole.html](https://1mhz.de/Pico64/konsole.html) (Chrome/Edge). Neue Befehle: `!m` Makros, `!c` neu koppeln, `!?` alle Einstellungen.
- Reset und Kernal-Umschaltung mit CE bzw. RESTORE (Pico64 ab 0.15.1) beschrieben.

### English

- **Macros on the F keys** (CBM2 0.5.2: CTRL + F1 … F10, C64 Keyboard 0.2.2: CTRL + F1 … F8): short = play, held 2 s = record, CTRL + F key = end. Up to 500 key presses per key, stored in the keyboard, also usable on USB.
- **CBM2: F9 and F10 are no longer preset** but free for your own macros (also without CTRL). In 0.5.1 F9 typed `LOAD,8,1` instead of `LOAD"*",8,1`.
- **Settings in the browser:** [1mhz.de/Pico64/konsole.html](https://1mhz.de/Pico64/konsole.html) (Chrome/Edge). New commands: `!m` macros, `!c` couple again, `!?` all settings.
- Reset and kernal switching with CE or RESTORE (Pico64 from 0.15.1) documented.

## v0.6.1 – 2026-12-02

### Deutsch

- CBM2 0.5.1, C64 Keyboard 0.2.1: Die Meldungen auf dem C64 (Info-Taste bzw. CTRL + C= + F1 und „gekoppelt …“) enden mit SHIFT + RETURN – der Cursor steht danach am Anfang der nächsten Zeile, ohne SYNTAX ERROR. Textpuffer auf 63 Zeichen vergrößert.

### English

- CBM2 0.5.1, C64 Keyboard 0.2.1: the messages on the C64 (info key or CTRL + C= + F1 and "gekoppelt …") end with SHIFT + RETURN – the cursor then stands at the start of the next line, no SYNTAX ERROR. Text buffer enlarged to 63 characters.

## v0.6.0 – 2026-11-28

### Deutsch

- **Koppeln** (CBM2 0.5.0, C64 Keyboard 0.2.0, nur Pico 2 W): Die Tastatur merkt sich einen Pico64 und verbindet sich nur noch mit ihm. C= + CTRL beim Einschalten = vergessen und neu koppeln; gekoppelt wird nur ein Pico64 in 10–40 cm Abstand (stärkstes Signal). Danach tippt die Tastatur „gekoppelt <Adresse> <Version> <Versorgung>“. LED blinkt beim Koppeln schnell.
- RP2040-Varianten: nur neue Versionsnummer.
- Übersetzt; mit mehreren Pico64 nebeneinander getestet ab v0.8.0.

### English

- **Coupling** (CBM2 0.5.0, C64 Keyboard 0.2.0, Pico 2 W only): the keyboard remembers one Pico64 and only connects to it. C= + CTRL while switching on = forget and couple again; only a Pico64 10–40 cm away is taken (strongest signal). Then the keyboard types "gekoppelt <address> <version> <supply>". The LED flashes fast while coupling.
- RP2040 variants: new version number only.
- Built; tested with several Pico64 side by side from v0.8.0.

## v0.5.0 – 2026-11-24

### Deutsch

- **Neu: C64 Keyboard 0.1.0** – dieselbe Platine mit einer originalen C64-Tastatur (Stecker umgedreht an J1), eigene Firmware `c64-keyboard_pico2w` / `c64-keyboard_rp2040`. Kabel oder Bluetooth zum Pico64, USB-Tastatur (RESTORE + F-Taste), Akku. CTRL + C= + F1 tippt Version und Versorgung. Getestet mit Pico 2 W (Bluetooth, Kabel) und YD-RP2040 (Kabel).
- CBM2-Firmware unverändert 0.4.4 (liegt dem Release wieder bei). Gleiche Quellen, Bauoption `-DKEYBOARD=c64`.

### English

- **New: C64 Keyboard 0.1.0** – the same PCB with an original C64 keyboard (plug turned round on J1), own firmware `c64-keyboard_pico2w` / `c64-keyboard_rp2040`. Cable or Bluetooth to the Pico64, USB keyboard (RESTORE + F key), battery. CTRL + C= + F1 types version and power supply. Tested with Pico 2 W (Bluetooth, cable) and YD-RP2040 (cable).
- CBM2 firmware unchanged at 0.4.4 (attached again). Same sources, build option `-DKEYBOARD=c64`.

## v0.4.4 – 2026-11-07

Erste Veröffentlichung / first public release.

### Deutsch

- CBM-II-Tastatur (500/600/700, US/ASCII) am C64 über den [Pico64 Keyboard](https://github.com/do2mad/pico64-keyboard) – ohne eigenes Kernal. Umsetzung nach Zeichen, F9/F10 als Makros (`LOAD"*",8,1` / `RUN`), CE = RESTORE.
- **Kabel** zum Pico64 (JST-XH 4-polig, 115200 Baud, etwa 3–5 ms Verzögerung, Strom vom C64) – braucht Pico64 ab 0.13.1.
- **Bluetooth** zum Pico64 / BT-64 / Blue-64 (nur Pico 2 W), ohne Kopplung.
- **USB-Tastatur** am Computer (MiSTer, PC/Mac deutsch/US, Auswahl mit CE + F-Taste) und USB-Konsole.
- **Akkubetrieb** mit Lademodul 4056, Stromsparen; **C= + F10** tippt Version und Versorgung.
- Zwei Firmware-Dateien: `cbm2-keyboard_pico2w` (Pico 2 W) und `cbm2-keyboard_rp2040` (YD-RP2040 / Pico 1, nur Kabel; Akkuspannung über Teiler an GP26, am Kabel keine Spannungsanzeige).
- Platine v1.0 (Gerber, Stückliste, Fotos in `hardware/`). Nachtrag 07.11.2026: Gerber mit Ausschnitt unter der Pico-Antenne, zwei Leitungen (GP17, GP21) mit mehr Abstand dazu verlegt, überarbeiteter Bestückungsdruck.

### English

- CBM-II keyboard (500/600/700, US/ASCII) on the C64 through the [Pico64 Keyboard](https://github.com/do2mad/pico64-keyboard) – no custom kernal. Translation by character, F9/F10 as macros (`LOAD"*",8,1` / `RUN`), CE = RESTORE.
- **Cable** to the Pico64 (JST-XH 4-pin, 115200 baud, about 3–5 ms latency, power from the C64) – needs Pico64 0.13.1 or newer.
- **Bluetooth** to the Pico64 / BT-64 / Blue-64 (Pico 2 W only), no pairing.
- **USB keyboard** on a computer (MiSTer, PC/Mac German/US, chosen with CE + F key) and USB console.
- **Battery operation** with a 4056 charger module, power saving; **C= + F10** types version and power supply.
- Two firmware files: `cbm2-keyboard_pico2w` (Pico 2 W) and `cbm2-keyboard_rp2040` (YD-RP2040 / Pico 1, cable only; battery voltage through a divider on GP26, no voltage readout on the cable).
- PCB v1.0 (Gerber, parts list, photos in `hardware/`). Update 2026-11-07: Gerber with a cut-out under the Pico antenna, two traces (GP17, GP21) rerouted with more clearance to it, reworked silkscreen.
