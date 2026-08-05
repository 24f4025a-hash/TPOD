# Parts and Provenance

This page separates parts recovered from the manufacturing package and build
history from details that still require a check against the physical TPOD.

## Confirmed by the Rev.B manufacturing package

| Item | Part |
| --- | --- |
| M5Stamp sockets | CONNFLY `DS1023-1x9SF11`, LCSC `C7509520`, two pieces |
| LCD board connector | PH2.0 right-angle 8P, LCSC `C2763699` |
| Microphone board connector | JST SH 1.0 mm 4P, LCSC `C160404` |
| Main/A/B switches | TS24CA side-push tactile, LCSC `C393942`, three pieces |
| Passives and ferrite | Exact values and LCSC codes are in `bom_jlc.csv` |

## Recovered from the prototype build history

| Item | Documented part or specification | Confidence |
| --- | --- | --- |
| Controller | M5Stack M5StampS3 BAT DIP; Switch Science SKU `11124` | High |
| Display | Physical marking `1.28\" TFT ver1.0 240*240 IC:GC9A01`; PH2.0 8P SPI module | High for electrical/mechanical family; sales SKU not yet checked on the physical unit |
| PDM microphone | Adafruit `4346`, also sold as Switch Science SKU `5892`; JST SH 4P `3V/GND/DAT/CLK` | Build target documented; Rev.B clock/data routing correction is pending |
| Microphone cable | 50 mm Qwiic/STEMMA QT cable; Switch Science SKU `6896` or equivalent | Compatible part confirmed; exact purchased brand TBD |
| LCD cable | PH2.0 8P female-to-female, straight-through, 10-20 cm | Compatible specification confirmed; exact purchased cable TBD |
| Battery | 3.7 V, 800 mAh, 2.96 Wh, single-cell LiPo | Capacity and energy confirmed; exact cell model, dimensions, connector, polarity, and protection remain to be verified |
| Key reel | Retractable key reel | Intentionally generic; no manufacturer or model is specified |

The display pin order is `VCC, GND, DIN, CLK, CS, DC, RST, BL`. The target
microphone module pin order is `3V, GND, DAT, CLK`, but the included Rev.B PCB
has a known clock/data reversal that is still awaiting a board revision. Check
continuity and polarity before applying power even when a cable is sold under
the same connector family.

## Mechanical files

The repository includes the audited watertight combined STL as a printing
candidate, not as a final enclosure release. The editable Blender source is
withheld until its embedded local path is removed and the intended source copy
is selected. The enclosure still requires design changes, so no existing
variant is designated final.

## Revision caveat

The current implemented behavior is GPIO1 record/confirm, GPIO3 down selection,
and GPIO2 mode/up/long-press exit. GPIO3 is also an ESP32-S3 strapping pin. The
PDM clock/data routing needs correction in the next PCB revision. Read
[`hardware/electronics/REVISION-NOTICE.md`](../hardware/electronics/REVISION-NOTICE.md)
before ordering or changing the pin assignment.
