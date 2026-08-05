# Assembly Notes

These notes summarize the current TPOD prototype wiring and the creator-confirmed
assembly order. Confirm every connector against the latest wiring diagram before
powering a build.

![TPOD assembly overview](assets/tpod-assembly-steps.jpg)

## Recommended Reproduction Path

The intended public build does not require redesigning TPOD. Use a matching
hardware release containing:

- Gerber ZIP, BOM, and CPL for ordering the assembled PCB;
- enclosure body and cover STL files;
- firmware identified as compatible with that PCB revision; and
- the Android companion from the same release.

Do not mix hardware revisions. The current Rev.B manufacturing snapshot has a
known PDM microphone CLK/DATA routing error and must not be ordered unchanged.
Wait for the corrected, audio-verified release or perform only a separately
documented and verified rework.

## Ordering the PCBA

1. Upload the matching Gerber ZIP to the PCB manufacturer's ordering page.
2. Enable PCB assembly and upload the matching BOM and CPL.
3. Inspect the board outline, layer count, assembly side, component rotations,
   connector orientation, and all substitution proposals in the preview.
4. Confirm that the Gerbers, BOM, CPL, firmware, and assembly notes carry the
   same revision identifier before paying.

Account details, order numbers, addresses, and other personal information must
be hidden in screenshots used for public documentation.

## Printing the Enclosure

Print the released body and cover STL files at 100% scale. The working enclosure
was produced in SLS nylon. Clean away loose powder or supports and remove sharp
edges without changing the connector and button openings.

### LCD retaining tabs

The LCD opening uses three separate retaining tabs. Test-fit the LCD without
forcing it.

If the opening is too tight:

1. Find the enclosure hole used to attach the retractable key reel.
2. Keep the LCD retaining tab that points toward that hole.
3. Carefully trim only the other two retaining tabs, a small amount at a time.
4. Stop when the LCD sits flat and its flex cable is not bent or pinched.
5. Confirm display orientation, then use a very small amount of cyanoacrylate or
   another plastic-compatible adhesive to secure the outer rim.

Keep adhesive and fumes away from the visible display surface, connector, and
flex cable. Allow the adhesive to cure fully before installing the battery or
closing the enclosure.

## Creator-Confirmed Assembly Order

1. Insert the M5StampS3 BAT into the two carrier-PCB sockets in the documented
   orientation.
2. Place the three printed button pieces into their side openings. Seat the LCD
   and confirm that every button moves freely.
3. Make and connect the LCD, microphone, and power leads. The microphone cable's
   original wire order cannot be connected unchanged: identify CLK, DATA, power,
   and ground from the wiring diagram. Do not copy wire colors from a photograph.
4. Connect the battery and route the wires away from sharp edges, button travel,
   PCB mounting points, and screw paths.
5. Place the carrier PCB into the enclosure and secure it with M4 screws.
6. Close the enclosure and tighten the side M4 screw.
7. Confirm that no screw reaches the PCB traces, display, battery, or wiring,
   then attach the retractable key reel and test it under gentle load.

The creator confirmed the M4 thread size, but not one universal screw length.
Choose the length separately for each mounting point against the printed part and
installed hardware. Tighten only enough to hold the assembly without bending the
PCB or crushing the nylon.

![The hardware inside TPOD](assets/tpod-open-enclosure.jpg)

### Microphone connector warning

The current microphone wiring is not a color-for-color or pin-for-pin connection
from the supplied cable. Build the connector from the signal names in the wiring
diagram and verify continuity before power-up. Rev.B also has the known PDM
CLK/DATA routing reversal described below. A later board revision will correct
this; the current photographs document the working prototype rather than an
order-ready cable pinout.

## Current Prototype

- Board: M5Stack M5StampS3 BAT
- Display: 1.28 inch 240x240 GC9A01 SPI TFT LCD
- Input: three buttons
- Audio: Adafruit 4346 / Switch Science 5892 PDM microphone build target
- Power: USB-C and a confirmed 3.7 V 800 mAh / 2.96 Wh LiPo through the M5StampS3 BAT
  power system

See [Parts and Provenance](parts-provenance.md) for the difference between
manufacturing-confirmed parts, documented prototype parts, and details that
still need to be read from the physical unit.

## Display Wiring

| M5StampS3 BAT | LCD | Purpose |
| --- | --- | --- |
| `3V3` | `VCC` | Power |
| `GND` | `GND` | Ground |
| `G5` / `GPIO5` | `DIN` / `SDA` | SPI MOSI |
| `G6` / `GPIO6` | `CLK` / `SCL` | SPI SCK |
| `G7` / `GPIO7` | `CS` | Chip select |
| `G4` / `GPIO4` | `DC` | Data/command |
| `G8` / `GPIO8` | `RST` | Reset |
| `G9` / `GPIO9` | `BL` / `BLK` | Backlight |

## Button Wiring

Buttons use internal pull-ups. Connect one side to GPIO and the other side to
ground.

| M5StampS3 BAT | Button | Current behavior |
| --- | --- | --- |
| `G1` / `GPIO1` | Main | Record / confirm clear task |
| `G2` / `GPIO2` | Up/mode | Enter clear mode / select previous / long-press exit |
| `G3` / `GPIO3` | Down | Move the clear-task selection down |

## PDM Microphone Test Wiring

> **Revision warning:** the included Rev.B PCB has a known PDM clock/data line
> reversal. The table below describes the intended firmware signals, not a
> manufacturing-approved correction. Update and verify the PCB before ordering.

| M5StampS3 BAT | PDM mic | Purpose |
| --- | --- | --- |
| `3V3` | `VDD` / `3V` | Power |
| `GND` | `GND` | Ground |
| `G10` / `GPIO10` | `CLK` / `BCLK` / `SCK` | PDM clock |
| `G11` / `GPIO11` | `DAT` / `DOUT` / `DATA` | PDM data |
| `GND` | `SEL` / `L/R` | Left channel selection |

## Firmware

See [`../firmware/README.md`](../firmware/README.md) for PlatformIO build and
upload commands.

The public firmware build is verified with the currently implemented button
behavior: GPIO1 record/confirm, GPIO3 down, and GPIO2 mode/up/long-press exit.
The corrected microphone routing and the selected public enclosure STL exports
remain release blockers for a manufacture-ready reproduction package.
