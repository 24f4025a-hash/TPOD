# Board Map

This is a human-readable map of the current revB PCB. It is generated from the
PCB/BOM/CPL information, not from an editable schematic.

## Major Parts

| Designator | Purpose | Part / value | Notes |
| --- | --- | --- | --- |
| `J_STAMP_L` | Left M5StampS3 BAT socket | CONNFLY DS1023-1x9SF11 | LCSC `C7509520` |
| `J_STAMP_R` | Right M5StampS3 BAT socket | CONNFLY DS1023-1x9SF11 | LCSC `C7509520` |
| `J_LCD1` | LCD connector | PH2.0 8P right-angle | LCSC `C2763699` |
| `J_MIC1` | PDM mic connector | JST SH 1.0 mm 4P | LCSC `C160404` |
| `SW_MAIN` | Main / record button | TS24CA side-push tact | LCSC `C393942` |
| `SW_A` | Mode/up button | TS24CA side-push tact | LCSC `C393942` |
| `SW_B` | Down-selection button | TS24CA side-push tact | LCSC `C393942` |

## Connector Pin Maps

### `J_LCD1`

| Pin | LCD signal | Board net | Firmware pin |
| --- | --- | --- | --- |
| 1 | `VCC` | `LCD_3V3` | `3V3` via `R_LCD_PWR` |
| 2 | `GND` | `GND` | `GND` |
| 3 | `DIN` | `LCD_MOSI` | `GPIO5` |
| 4 | `CLK` | `LCD_SCK` | `GPIO6` |
| 5 | `CS` | `LCD_CS` | `GPIO7` |
| 6 | `DC` | `LCD_DC` | `GPIO4` |
| 7 | `RST` | `LCD_RST` | `GPIO8` |
| 8 | `BL` | `LCD_BLK` | `GPIO9` via `R_BLK_SER` |

### `J_MIC1`

> **Not manufacturing-final:** the Rev.B microphone CLK/DAT lines were found
> to be reversed relative to the intended module connection. The entries below
> describe the supplied snapshot. Correct and verify the next PCB revision.

| Pin | Mic signal | Board net | Firmware pin |
| --- | --- | --- | --- |
| 1 | `3V` | `MIC_PWR` | `3V3_L2` through `FB_MIC1` |
| 2 | `GND` | `GND` | `GND` |
| 3 | `DAT` | `MIC_PDM_DAT` | `GPIO11` through `R_MIC_DAT` |
| 4 | `CLK` | `MIC_PDM_CLK` | `GPIO10` through `R_MIC_CLK` |

### `J_STAMP_L`

| Pad | M5 label | Board net |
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

### `J_STAMP_R`

| Pad | M5 label | Board net |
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

## Placement Coordinates

The JLCPCB CPL uses these major component centers:

| Designator | X | Y | Rotation | Layer |
| --- | ---: | ---: | ---: | --- |
| `J_LCD1` | 116.750000 | -90.750000 | 90 | Top |
| `J_MIC1` | 80.750000 | -91.000000 | 270 | Top |
| `J_STAMP_L` | 91.880000 | -80.915000 | 90 | Top |
| `J_STAMP_R` | 107.120000 | -80.915000 | 90 | Top |
| `SW_MAIN` | 116.095837 | -75.330761 | 315 | Top |
| `SW_A` | 83.096016 | -74.904163 | 45 | Top |
| `SW_B` | 83.888909 | -107.361092 | 135 | Top |

Always confirm orientation in JLCPCB's assembly preview before ordering.
