# Assembly Notes

These notes summarize the current TPOD prototype wiring. Confirm against the
latest schematic before building a public release.

## Current Prototype

- Board: M5Stack M5StampS3 BAT
- Display: 1.28 inch 240x240 GC9A01 SPI TFT LCD
- Input: three buttons
- Audio: PDM microphone experiments
- Power: USB-C and 3.7 V LiPo through the M5StampS3 BAT power system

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
| `G2` / `GPIO2` | Down | Select next task in clear mode |
| `G3` / `GPIO3` | Up/mode | Enter clear mode / select previous / long-press exit |

## PDM Microphone Test Wiring

| M5StampS3 BAT | PDM mic | Purpose |
| --- | --- | --- |
| `3V3` | `VDD` / `3V` | Power |
| `GND` | `GND` | Ground |
| `G10` / `GPIO10` | `CLK` / `BCLK` / `SCK` | PDM clock |
| `G11` / `GPIO11` | `DAT` / `DOUT` / `DATA` | PDM data |
| `GND` | `SEL` / `L/R` | Left channel selection |

## Firmware

See `tpodesp32/README.md` for PlatformIO build and upload commands.

Primary public firmware environment still needs final confirmation before the
first release.
