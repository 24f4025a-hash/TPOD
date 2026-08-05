# Human-Readable Circuit Notes

This file is the readable companion to the schematic and PCB files. It should
stay much easier to read than the raw EDA schematic or KiCad PCB source.

## Current Source Status

The current public hardware package includes PCB and manufacturing data, but not
the editable schematic source.

Present:

- `pcb/tpods_revB_SOCKETFIX_15P24_ROUTED_BIGVIA_HOLECLR.kicad_pcb`
- `pcb/tpods_revB_SOCKETFIX_15P24_ROUTED_BIGVIA_HOLECLR.kicad_pro`
- `fabrication/jlcpcb/gerber_drill_jlc_protel/`
- `bom/bom_jlc.csv`
- `assembly/pick-and-place/cpl_jlc.csv`

Not found yet:

- `tpods_revB_SOCKETFIX_15P24_UNROUTED.kicad_sch`

That schematic filename is referenced inside the KiCad PCB file as the original
sheet file. Until it is found, this document reconstructs the circuit from PCB
net names, connector footprints, firmware pin definitions, BOM, and CPL files.

## Block Diagram

The current revB board is an M5StampS3 BAT carrier-style board:

```mermaid
flowchart LR
  USB["USB-C / PC power"] --> M5["M5StampS3 BAT"]
  BAT["3.7 V LiPo battery"] --> M5
  M5 --> PM1["On-board PM1 power management"]
  M5 -- "SPI" --> LCD["1.28 inch GC9A01 240x240 LCD"]
  M5 -- "GPIO to GND, internal pullups" --> BTN["3 buttons"]
  M5 -- "PDM" --> MIC["PDM microphone"]
  M5 -- "BLE UART-style service" --> APP["PC / mobile app"]
```

## Signal Groups

### Display

| Net name | M5StampS3 BAT pin | LCD pin | Notes |
| --- | --- | --- | --- |
| `LCD_3V3` | `3V3` | `VCC` | Use 3.3 V unless the LCD module explicitly requires otherwise |
| `GND` | `GND` | `GND` | Shared ground |
| `LCD_MOSI` | `GPIO5` / `G5` | `DIN` / `SDA` | SPI data |
| `LCD_SCLK` | `GPIO6` / `G6` | `CLK` / `SCL` | SPI clock |
| `LCD_CS` | `GPIO7` / `G7` | `CS` | Chip select |
| `LCD_DC` | `GPIO4` / `G4` | `DC` | Data/command |
| `LCD_RST` | `GPIO8` / `G8` | `RST` | Display reset |
| `LCD_BL` | `GPIO9` / `G9` | `BL` / `BLK` | Backlight control |

Board connector:

| Designator | Part | Notes |
| --- | --- | --- |
| `J_LCD1` | PH2.0 8P right-angle LCD connector | LCSC `C2763699`; pin order `VCC GND DIN CLK CS DC RST BL` |
| `R_LCD_PWR` | 0 ohm | Links `3V3_L2` to `LCD_3V3` |
| `C_LCD1` | 10 uF | LCD rail bulk/decoupling |
| `R_BLK_SER` | 1 k | Backlight control series resistor |
| `R_BLK_PD` | 100 k | Backlight pull-down |

Firmware settings:

| Setting | Value |
| --- | --- |
| Display controller | GC9A01 |
| Resolution | 240 x 240 |
| `TFT_ROTATION` | `3` in the ADPCM mic environment |
| `TFT_INVERT` | `1` |
| SPI write clock | 2 MHz |

### Buttons

Buttons connect from GPIO to ground. Firmware uses internal pull-ups.

| Board net | GPIO | Designator | Function |
| --- | --- | --- | --- |
| `SW_MAIN` | `GPIO1` | `SW_MAIN` | Record / confirm clear-task action |
| `SW_A` | `GPIO2` | `SW_A` | Enter clear mode / move up / long-press exit |
| `SW_B` | `GPIO3` | `SW_B` | Move selection down in clear-task mode |

Each switch has a 10 k pull-up and 47 nF debounce capacitor:

| Switch | Pull-up | Debounce capacitor |
| --- | --- | --- |
| `SW_MAIN` | `R_SW_MAIN_PU` | `C_SW_MAIN_DB` |
| `SW_A` | `R_SW_A_PU` | `C_SW_A_DB` |
| `SW_B` | `R_SW_B_PU` | `C_SW_B_DB` |

### PDM Microphone

> The Rev.B manufacturing snapshot has a known PDM clock/data reversal. The
> following names describe the snapshot and intended signals; a corrected PCB
> assignment is still pending and must be verified before manufacture.

| Net name | M5StampS3 BAT pin | PDM mic pin | Notes |
| --- | --- | --- | --- |
| `MIC_PWR` | `3V3_L2` through ferrite bead | `3V` | Filtered microphone power |
| `GND` | `GND` | `GND` | Ground |
| `MIC_PDM_CLK` | `GPIO10` / `G10` via `MIC_PDM_CLK_SOC` | `CLK` | PDM clock |
| `MIC_PDM_DAT` | `GPIO11` / `G11` via `MIC_PDM_DAT_SOC` | `DAT` | PDM data |

Firmware sample rate: 16 kHz.

Board connector and filtering:

| Designator | Part | Notes |
| --- | --- | --- |
| `J_MIC1` | JST SH 1.0 mm 4P | LCSC `C160404`; pin order `3V GND DAT CLK` |
| `FB_MIC1` | 600 ohm at 100 MHz ferrite bead | Filters mic power |
| `C_MIC1` | 100 nF | Mic rail decoupling |
| `C_MIC2` | 2.2 uF | Mic rail bulk/decoupling |
| `R_MIC_CLK` | 22 ohm | Series resistor on PDM clock |
| `R_MIC_DAT` | 22 ohm | Series resistor on PDM data |
| `R_MIC_PD` | 100 k | Pull-down around mic power/data domain |

### Power

| Area | Current note |
| --- | --- |
| Battery | 3.7 V, 800 mAh, 2.96 Wh single-cell LiPo |
| Charging | M5StampS3 BAT / PM1-managed charging |
| USB power | PC USB-C can power and program the device |
| PM1 I2C | `GPIO48` SDA, `GPIO47` SCL, internal to the M5StampS3 BAT setup |

The carrier exposes the M5StampS3 BAT through two 1x9 socket footprints:

### Left Socket: `J_STAMP_L`

| Socket pad | M5 label | Board net / use |
| --- | --- | --- |
| 1 | `GND` | `GND` |
| 2 | `WAKE` | not connected |
| 3 | `G11` | `MIC_PDM_DAT_SOC` |
| 4 | `G10` | `MIC_PDM_CLK_SOC` |
| 5 | `G9` | `LCD_BLK_SOC` |
| 6 | `G8` | `LCD_RST` |
| 7 | `BAT` | not connected |
| 8 | `3V3` | `3V3_L2` |
| 9 | `5VIN` | not connected |

### Right Socket: `J_STAMP_R`

| Socket pad | M5 label | Board net / use |
| --- | --- | --- |
| 1 | `G7` | `LCD_CS` |
| 2 | `G6` | `LCD_SCK` |
| 3 | `5VOUT` | not connected |
| 4 | `GND` | `GND` |
| 5 | `G5` | `LCD_MOSI` |
| 6 | `G4` | `LCD_DC` |
| 7 | `G3` | `SW_B` |
| 8 | `G2` | `SW_A` |
| 9 | `G1` | `SW_MAIN` |

## Manufacturing Files

JLCPCB-ready files are stored in:

```text
hardware/electronics/fabrication/jlcpcb/gerber_drill_jlc_protel/
hardware/electronics/bom/bom_jlc.csv
hardware/electronics/assembly/pick-and-place/cpl_jlc.csv
```

Gerber/drill files:

| File | Meaning |
| --- | --- |
| `TPODS_ADJ2.GTL` | Top copper |
| `TPODS_ADJ2.GBL` | Bottom copper |
| `TPODS_ADJ2.G2L` | Inner layer 2 |
| `TPODS_ADJ2.G3L` | Inner layer 3 |
| `TPODS_ADJ2.GTS` | Top solder mask |
| `TPODS_ADJ2.GBS` | Bottom solder mask |
| `TPODS_ADJ2.GTO` | Top silkscreen |
| `TPODS_ADJ2.GBO` | Bottom silkscreen |
| `TPODS_ADJ2.GKO` | Board outline / keepout |
| `TPODS_ADJ2.XLN` | Drill file |

## Schematic Formatting Plan

When the real schematic source is added, publish both:

- Editable EDA source in `hardware/electronics/schematic/`
- Human-readable PDF/PNG exports grouped by block:
  - Power and battery
  - ESP32/M5StampS3 BAT module
  - Display connector
  - Buttons
  - PDM microphone
  - Test pads and debug/programming

Recommended readability rules:

- Use block titles and page numbers.
- Use net labels instead of long crossing wires.
- Put connector pin numbers next to signal names.
- Keep power nets at top and ground at bottom where possible.
- Add notes for active-low/active-high behavior.
- Add warning callouts for LiPo polarity, 3.3 V-only modules, and untested
  revisions.
- Export at A3 or letter landscape plus a high-resolution PNG for GitHub.
