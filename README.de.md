# CBM2 Keyboard

*English version: [README.md](README.md)*

Mit dem **CBM2 Keyboard** läuft eine Tastatur der **CBM-II-Serie** (Commodore 500/600/700, hier die
US/ASCII-Version aus dem 610) am **Commodore 64** – ohne eigenes Kernal und ohne Eingriff in den C64.
Ein Raspberry Pi Pico liest die Tastatur aus und schickt die Tasten an einen
[Pico64 Keyboard](https://github.com/do2mad/pico64-keyboard)-Adapter im C64 – per **Kabel** oder
**Bluetooth**. An einem Computer arbeitet er zusätzlich als **USB-Tastatur** (MiSTer, PC, Mac).
Mit anderer Firmware passt auf dieselbe Platine auch eine **originale C64-Tastatur** (siehe unten).

```
CBM-II-Tastatur ──22 Leitungen──> Pico ──Kabel (4-pol.) oder Bluetooth──> Pico64 Keyboard im C64
                                    └────────────USB─────────────────────> MiSTer / PC / Mac
```

![CBM2 Keyboard mit Pico 2 W und Akku](hardware/images/pico2w-battery.jpg)

## Zwei Varianten

| | **Pico 2 W** (RP2350) | **RP2040** (YD-RP2040 oder Pico 1) |
|---|---|---|
| Verbindung zum C64 | Kabel **oder** Bluetooth | nur Kabel |
| USB-Tastatur | ja | ja |
| Akku | ja, mit Spannungsanzeige | möglich; Spannung nur mit Teiler an GP26 |
| Firmware | `cbm2-keyboard_pico2w_v…uf2` | `cbm2-keyboard_rp2040_v…uf2` |

Beide Varianten sitzen auf derselben schwarzen Platine. Die Firmware erkennt das Board nicht selbst –
bitte die passende Datei wählen. Eine falsche Datei nimmt der Pico gar nicht erst an.

![RP2040-Variante an der CBM-II-Tastatur](hardware/images/rp2040-keyboard.jpg)

**Zum Pico64 passt dessen Firmware ab 0.13.1** – für die schnelle Kabelverbindung brauchen beide
mindestens Pico64 0.13.1 und CBM2 0.4.2.

## Anschließen

### Kabel zum Pico64 (empfohlen)

JST-XH 4-polig, 1:1 verdrahtet:

| Pin | Funktion |
|---|---|
| 1 | Daten (CBM2 GP28 → 330 Ω → Pico64 GP17) |
| 2 | Kabel-Erkennung (GP22, im Kabel auf GND) |
| 3 | Strom (Pico64 VSYS → 1N5817 → VSYS) |
| 4 | GND |

Ist das Kabel gesteckt, ist Bluetooth aus und der Strom kommt vom C64. Die Verzögerung liegt bei etwa
3–5 ms – Spiele wie Frogger laufen wie mit der Originaltastatur.

### Bluetooth (nur Pico 2 W)

Ohne Kabel verbindet sich der Pico 2 W per Bluetooth mit **seinem** Pico64 (oder BT-64 / Blue-64) –
ohne PIN und ohne App. Nach einer Minute ohne Erfolg sucht er langsamer, um Strom zu sparen.

**Koppeln (ab 0.5.0, bis zu 4 Pico64 ab CBM2 0.5.4 / C64 Keyboard 0.2.4):** Die Tastatur merkt sich
**bis zu 4 Pico64** und verbindet sich nur mit ihnen – egal wie weit weg, auch wenn noch andere Pico64
im Raum sind. Sind mehrere davon an, nimmt sie den mit dem stärksten Signal.

1. **C= + CTRL beim Einschalten halten** (eine neue Tastatur koppelt beim ersten Einschalten von selbst).
   Der neue Pico64 kommt **dazu**, die schon gekoppelten bleiben; sind es 4, ersetzt er den am längsten
   nicht benutzten.
2. Die Tastatur **10–40 cm an den gewünschten C64** halten (bei geschlossenem Gehäuse eher dichter).
   Die LED blinkt schnell, solange gesucht wird. Es wird nur ein Pico64 in der Nähe genommen, der
   stärkste gewinnt.
3. Gekoppelt: Die Tastatur tippt auf dem C64 z. B. `gekoppelt 3f2a cbm2 v0.5.0 akku 3.92v 80%` –
   die letzten Stellen der Adresse des Pico64, Firmware und Versorgung.

Das schützt vor Verwechslungen, ist aber keine Sperre: Die App oder andere Geräte können sich weiter
mit dem Pico64 verbinden.

**Zu einem anderen C64 wechseln (ab 0.5.4 / 0.2.4):** **C= allein 1,5 s halten, dann + / −** = nächster /
voriger gekoppelter C64, der gerade an ist (+ und − gehen dabei nicht an den C64; ausgeschaltete werden
übersprungen). Drückt man vor Ablauf der 1,5 s eine andere Taste, bleibt C= ein normales C= (z. B.
C= + SHIFT für den Zeichensatz). Gleiche Kombination wie bei Svens Tastatur (C64 Keyboard Pico 0.2.16).
Gekoppelte Pico64 vergessen: Einstellungsseite „C64 & Profile“ oder `!cf1` … `!cf4`.

### USB

An einem Computer meldet sich der Pico als **USB-Tastatur** mit Konsole – aber nur, solange keine
Verbindung zum C64 besteht. Die Ausgabe passt man auf das Zielsystem an (wird gespeichert):

| Tasten | Ausgabe |
|---|---|
| CE + F1 | MiSTer (CE allein = F11, das OSD-Menü) |
| CE + F3 | PC, deutsches Layout |
| CE + F5 | PC, US-Layout |
| CE + F7 | Mac, deutsches Layout |
| CE + F8 | Mac, US-Layout |

### Akku

Ein LiPo-Akku (z. B. 650 mAh) über das Lademodul **4056 + DW01**: Akku an B+/B−, **OUT+** über den
Schalter-Jumper und eine 1N5817 an VSYS, **GND an OUT−** (nicht an B−). Ladestrom des Moduls mit R3
an den Akku anpassen (bei 650 mAh R3 = 2,4 kΩ statt 1,2 kΩ). Geladen wird über die USB-C-Buchse des
Lademoduls.

## LED

| LED | Bedeutung |
|---|---|
| kurzer Blitz jede Sekunde | sucht eine Verbindung |
| schnelles Blinken | koppelt: Tastatur nah an den C64 halten |
| kurzer Blitz alle 4 Sekunden | verbunden (Kabel oder Bluetooth) |

## Version und Akku abfragen: C= + F10

**C= + F10** tippt Version und Versorgung auf den Bildschirm, zum Beispiel:

| Situation | Text |
|---|---|
| Pico 2 W am Akku | `cbm2 v0.4.4 akku 3.92v 80%` |
| Pico 2 W an USB / am Kabel | `cbm2 v0.4.4 usb 4.78v` / `cbm2 v0.4.4 kabel 4.70v` |
| RP2040 am Kabel | `cbm2 v0.4.4 rp2040 kabel` |
| RP2040 mit Teiler am Akku | `cbm2 v0.4.4 rp2040 akku 3.92v 80%` |
| RP2040 ohne Teiler | `cbm2 v0.4.4 rp2040` |

## Tastenbelegung

Die Tasten werden **nach Zeichen** umgesetzt – es kommt an, was auf der Kappe steht.

| CBM-II | C64 |
|---|---|
| Buchstaben | Buchstaben, mit SHIFT Grafikzeichen |
| 1–0 mit SHIFT | ! @ # $ % ↑ & * ( ) wie aufgedruckt |
| ; : ' " , < . > / ? = + - [ ] | wie aufgedruckt |
| ← / £ | ←, mit SHIFT £ |
| π | π |
| F1–F8 | F1–F8 (F2 = SHIFT + F1 usw.) |
| F9, F10 | spielen ihr aufgenommenes Makro (ab 0.5.2, siehe unten) |
| CTRL + F1–F10 | Makros (ab 0.5.2, siehe unten) |
| C= + F10 | Version und Versorgung |
| Cursortasten | CRSR |
| CLR/HOME, INS/DEL, RUN/STOP | gleich |
| OFF/RVS | RVS ON (CTRL + 9), mit SHIFT RVS OFF (CTRL + 0) |
| NORM/GRAPH | Zeichensatz wechseln (SHIFT + C=) |
| ESC | ← |
| RETURN, ENTER | RETURN |
| Ziffernblock | Ziffern und + - * / . ?, 00 tippt zwei Nullen |
| CE | **RESTORE** |
| CTRL / C= + Ziffer | Ziffer bleibt Ziffer (Farben, RVS) |
| SHIFT, SHIFT LOCK, CTRL, C= | gleich |

## Makros auf den F-Tasten (ab 0.5.2, C64 Keyboard ab 0.2.2)

Auf **CTRL + F1 … F10** (C64-Tastatur: F1 … F8, F2 / F4 / F6 / F8 mit SHIFT) lässt sich je ein Makro
mit bis zu 500 Tastendrücken aufnehmen – auch RETURN, Cursortasten, Farben und Grafikzeichen.

| Tasten | Wirkung |
|---|---|
| CTRL + F-Taste kurz | Makro abspielen |
| CTRL + F-Taste 2 s halten | aufnehmen: Nach dem Loslassen erscheint `f1 aufnahme jetzt, ende: ctrl+f1`, dann tippen. Die LED blinkt schnell. |
| CTRL + F-Taste während der Aufnahme | Aufnahme beenden und speichern |
| F9 / F10 allein (nur CBM-II) | Makro abspielen |

Die Makros liegen in der Tastatur: Sie gelten an jedem C64 und auch als USB-Tastatur am MiSTer / PC, und
ein Firmware-Update lässt sie stehen. Am Computer lassen sie sich unter
[1mhz.de/Pico64/konsole.html](https://1mhz.de/Pico64/konsole.html) eintippen und ändern. F9 und F10 sind
nicht mehr vorbelegt; die alten Texte kommen mit `!m9 load"*",8,1|` und `!m10 run|` zurück.

Beim Abspielen geht SHIFT (CTRL, C=) 25 ms vor der Taste runter und danach wieder hoch, wie beim Tippen
von Hand (ab 0.5.4 / 0.2.4 – vorher kam am C64U ab und zu „lo“ statt „lO“ an).

**F-Tasten-Sätze (ab 0.5.4 / 0.2.4):** Es gibt **3 Sätze** Makros, z. B. für BASIC, Assembler und
Spiele; die bisherigen sind Satz 1. **C= allein 1,5 s halten, dann 1 / 2 / 3** wählt den Satz – die
Tastatur tippt zur Bestätigung z. B. `f-satz 2 turbo ass` auf den C64. **Jeder gekoppelte C64 und das
Kabel merken sich ihren Satz.** Namen, Wahl und Sicherung aller Sätze: Einstellungsseite oder Konsole
(`!ms`, `!ms2`, `!mn2 <name>`).

## Reset und Kernal-Umschaltung am C64

Das macht der Pico64 (ab 0.15.1, dort verdrahtet und eingeschaltet), die Tastatur löst es aus.
**CE** ist die RESTORE-Taste der CBM-II-Tastatur:

| CBM-II-Tastatur | C64-Tastatur | Wirkung |
|---|---|---|
| CE + 1 … 8 | RESTORE + 1 … 8 | Kernal wählen |
| CE 2 s halten | RESTORE 2 s halten | Reset |
| CE 4 s halten | RESTORE 4 s halten | Hard-Reset |
| CTRL + C= + F5 | CTRL + C= + F5 | Kernal-Funktion des Pico64 ein / aus |
| CTRL + C= + F3 | CTRL + C= + F3 | Zustand des Pico64 auf den Bildschirm tippen |

## Auch für die C64-Tastatur: C64 Keyboard

Dieselbe Platine nimmt auch eine **originale C64-Tastatur** auf – ohne Umbau, nur mit anderer
Firmware (`c64-keyboard_pico2w_v….uf2` bzw. `c64-keyboard_rp2040_v….uf2`). So wird die C64-Tastatur
zur kabellosen Tastatur für einen Pico64 in einem anderen C64, per Kabel oder Bluetooth, oder zur
USB-Tastatur.

- **Stecker:** den 20-poligen C64-Stecker **umgedreht** an das Ende von J1 stecken – C64-Pin 1 auf
  J1 Pin 23, der Kodierplatz (C64-Pin 2) auf den Kodierplatz J1 Pin 22. J1 Pin 1–3 bleiben frei.
- **Wie beim CBM2 Keyboard:** Kabel oder Bluetooth zum Pico64, USB-Tastatur, Akku, Stromsparen, LED,
  Makros auf CTRL + F1 … F8.
- **USB-Ausgabe** wählen mit **RESTORE + F1 / F3 / F5 / F7 / F8** (MiSTer, PC deutsch, PC US,
  Mac deutsch, Mac US), RESTORE allein = F11 beim MiSTer.
- **CTRL + C= + F1** tippt Version und Versorgung, z. B. `c64kb v0.2.2 akku 3.92v 80%` – der Cursor
  steht danach am Anfang der nächsten Zeile (ab 0.2.1).
- Tasten kommen 1:1 an – Buchstaben wiederholen sich wie beim echten C64 nicht von selbst;
  `POKE 650,128` schaltet die Wiederholung für alle Tasten ein.
- Pin 4 des C64-Steckers (+5 V) bleibt unbenutzt. Beleuchtete Ersatztastaturen, die dort 5 V für
  LEDs brauchen, leuchten nicht.

| C64-Stecker | J1 | Pico |
|---|---|---|
| 1 GND | 23 | GP21 (auf Low) |
| 3 RESTORE | 21 | GP20 |
| 4 +5 V | 20 | GP19 (unbenutzt) |
| 13, 19, 18, 17, 16, 15, 14, 20 (PA0–PA7) | 11, 5, 6, 7, 8, 9, 10, 4 | GP10, GP4, GP5, GP6, GP7, GP8, GP9, GP3 |
| 12, 11, 10, 5, 8, 7, 6, 9 (PB0–PB7) | 12, 13, 14, 19, 16, 17, 18, 15 | GP11, GP12, GP13, GP18, GP15, GP16, GP17, GP14 |

Getestet: Pico 2 W per Bluetooth und per Kabel, YD-RP2040 per Kabel.

| | | |
|---|---|---|
| ![C64-Tastatur mit Pico 2 W](hardware/images/c64kb-pico2w.jpg) | ![C64-Tastatur mit YD-RP2040](hardware/images/c64kb-rp2040.jpg) | ![J1 Pin 1–3 frei](hardware/images/c64kb-free-pins.jpg) |
| mit Pico 2 W und Akku | mit YD-RP2040 und Akku | J1 Pin 1–3 bleiben frei |

## Firmware aufspielen

Am einfachsten auf der [Flash-Seite](https://1mhz.de/Pico64/) – direkt aus Chrome oder Edge. Oder die
passende UF2-Datei aus dem [neuesten Release](https://github.com/do2mad/cbm2-keyboard/releases/latest)
herunterladen, den Pico in den Bootloader bringen und die Datei auf das Laufwerk ziehen.

- **Pico 2 W:** BOOTSEL gedrückt halten und USB einstecken.
- **YD-RP2040:** BOOT gedrückt halten und kurz RST drücken (oder BOOT halten und USB einstecken).

Der Pico kann dabei eingebaut bleiben; der C64 sollte ausgeschaltet sein.

## Für Selbstbauer: Anschlüsse am Pico

| Pico | Funktion |
|---|---|
| GP0–GP5 | Tastatur Zeilen C0–C5 |
| GP6–GP13 | Tastatur Spalten R7 … R0 |
| GP14–GP21 | Tastatur Spalten R15 … R8 |
| GP22 | Kabel-Erkennung (im Kabel auf GND) |
| GP28 | Daten zum Pico64 (über 330 Ω an dessen GP17) |
| GP26 | nur RP2040: Spannungsteiler Vin – 100 kΩ – GP26 – 100 kΩ – GND (optional) |
| VSYS / Vin | 5 V vom Kabel bzw. Akku, jeweils über eine 1N5817 |

Die Tastatur hat einen 23-poligen Stecker (2,54 mm, 22 Kontakte belegt, ein Kodierplatz).

**Platine:** Gerber-Dateien, Stückliste und Fotos in [hardware/](hardware/README.de.md).

## Einstellungen im Browser und Konsole

**Am bequemsten (ab 0.5.2 / C64 Keyboard 0.2.2):** [1mhz.de/Pico64/konsole.html](https://1mhz.de/Pico64/konsole.html)
– Tastatur per USB anstecken, „Verbinden“ (Chrome / Edge). Makros, USB-Ausgabe, Verbindung und Status zum
Anklicken, dazu die Konsole mit erklärter Befehlsliste.

Oder mit einem Terminal (115200 Baud):

| Befehl | Wirkung |
|---|---|
| `!s`, `!v` | Status, Spannung |
| `d` | Tastenlog an / aus |
| `!r`, `!c` | Bluetooth neu suchen, einen weiteren Pico64 dazu koppeln |
| `!cn`, `!cp`, `!cf1` … `!cf4` | nächster / voriger gekoppelter C64, Pico64 auf diesem Platz vergessen |
| `!u`, `!u0` … `!u4` | USB-Ausgabe zeigen, wählen |
| `!m` | alle Makros zeigen |
| `!m1 <text>`, `!m1-` | Makro F1 setzen (`\|` = RETURN), leeren |
| `!mr1`, `!mp1` | Makro F1 aufnehmen, abspielen |
| `!ms`, `!ms2`, `!mn2 <name>` | F-Tasten-Sätze zeigen, Satz 2 wählen, Satz 2 benennen |
| `!?` | alle Einstellungen als Datenzeilen (für die Browser-Seite) |

## Firmware selbst bauen

Raspberry Pi Pico SDK 2.2.0 (mit den Submodulen `cyw43-driver`, `btstack`, `tinyusb`), CMake, Arm-GNU-Toolchain:

```sh
cd firmware
cmake -S . -B build -DPICO_SDK_PATH=/pfad/zu/pico-sdk                          # Pico 2 W
cmake --build build                    # -> build/cbm2_keyboard.uf2
cmake -S . -B build-rp2040 -DPICO_BOARD=pico -DPICO_SDK_PATH=/pfad/zu/pico-sdk  # RP2040
cmake --build build-rp2040
```

Für die C64-Tastatur zusätzlich `-DKEYBOARD=c64` angeben (ergibt `c64_keyboard.uf2`).

USB-Kennung: vorerst die Test-Kennung `1209:0001` von pid.codes.

## Forum

Fragen, Fotos, Erfahrungen: der Thread im Retro-Forum
[1mhz.de – Pico64-Keyboard, SPL BT-64 oder Blue-64 Tastaturadapter](https://1mhz.de/forum/thread/8761-pico64-keyboard-spl-bt-64-oder-blue-64-tastaturadapter/).
Fehlerberichte und Wünsche gern auch als GitHub-Issue.

## Lizenz

- Firmware © 2026 Martin Oswald – [1mhz.de](https://1mhz.de), [MIT-Lizenz](LICENSE)
- Hardware (Platine) © 2026 Martin Oswald, [CC BY-NC-SA 4.0](LICENSE-HARDWARE.md) – nicht-kommerziell
- Nutzt Raspberry Pi Pico SDK, TinyUSB, BTstack und den CYW43-Treiber – siehe [NOTICE](NOTICE)

Änderungen: [CHANGELOG.md](CHANGELOG.md)

Commodore ist eine Marke ihrer jeweiligen Inhaber. Dieses Projekt steht in keiner Verbindung zu
ihnen oder zu Raspberry Pi Ltd.
