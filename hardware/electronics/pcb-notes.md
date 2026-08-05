# PCB Notes

This document records PCB layout information for the current revB PCB source and
JLCPCB manufacturing package.

## Current PCB Status

Editable PCB source is present:

- `pcb/tpods_revB_SOCKETFIX_15P24_ROUTED_BIGVIA_HOLECLR.kicad_pcb`
- `pcb/tpods_revB_SOCKETFIX_15P24_ROUTED_BIGVIA_HOLECLR.kicad_pro`

The matching editable schematic source is not present yet. The PCB references
`tpods_revB_SOCKETFIX_15P24_UNROUTED.kicad_sch` as its source sheet file.

Manufacturing outputs should go under:

```text
hardware/electronics/fabrication/gerber/
hardware/electronics/fabrication/drill/
hardware/electronics/assembly/pick-and-place/
```

The current JLCPCB outputs are stored under
`hardware/electronics/fabrication/jlcpcb/gerber_drill_jlc_protel/`.

## Connector and Placement Guidance

### Display Connector

Pin order should be clearly marked on silkscreen:

```text
VCC GND DIN CLK CS DC RST BL
```

Recommended silkscreen labels:

- `3V3`
- `GND`
- `MOSI`
- `SCLK`
- `CS`
- `DC`
- `RST`
- `BL`

### Buttons

- Place three buttons where they can be operated without pressing the display or
  battery.
- Route each button from GPIO to ground.
- Add nearby silkscreen labels: `MAIN`, `NEXT`, `CLEAR/PREV`.

Current revB nets:

| Button | GPIO | Net | Pull-up | Debounce |
| --- | --- | --- | --- | --- |
| Main | `GPIO1` | `SW_MAIN` | `R_SW_MAIN_PU` 10 k | `C_SW_MAIN_DB` 47 nF |
| A / Mode-up | `GPIO2` | `SW_A` | `R_SW_A_PU` 10 k | `C_SW_A_DB` 47 nF |
| B / Down | `GPIO3` | `SW_B` | `R_SW_B_PU` 10 k | `C_SW_B_DB` 47 nF |

### PDM Microphone

- Rev.B has a known PDM clock/data line reversal. Correct the PCB routing and
  verify the intended connector pin order before generating new Gerbers.
- Keep the microphone acoustic port unobstructed.
- Avoid placing it directly under a sealed wall of the enclosure.
- Keep PDM clock/data short and away from noisy power traces where practical.
- Mark channel select behavior on silkscreen or assembly notes.

### Battery and Power

- Mark LiPo connector polarity clearly.
- Keep battery away from sharp print edges, screw posts, and hot components.
- Leave mechanical room for battery swelling and strain relief.
- Add test pads for `VBAT`, `3V3`, `5V/USB`, and `GND` if the board has room.

## Suggested Net Names

| Function | Suggested net |
| --- | --- |
| LCD power | `LCD_3V3` |
| LCD MOSI | `LCD_MOSI` |
| LCD clock | `LCD_SCLK` |
| LCD chip select | `LCD_CS` |
| LCD data/command | `LCD_DC` |
| LCD reset | `LCD_RST` |
| LCD backlight | `LCD_BL` |
| Main button | `BTN_MAIN` |
| Next button | `BTN_NEXT` |
| Previous/clear button | `BTN_PREV_CLEAR` |
| PDM clock | `PDM_CLK` |
| PDM data | `PDM_DATA` |
| Battery voltage | `VBAT` |
| 3.3 V rail | `3V3` |

Current revB also uses:

| Net | Purpose |
| --- | --- |
| `3V3_L2` | Main 3.3 V rail from M5StampS3 BAT socket |
| `MIC_PWR` | Filtered PDM microphone power rail |
| `MIC_PDM_CLK_SOC` | SOC-side mic clock before series resistor |
| `MIC_PDM_CLK` | Connector-side mic clock |
| `MIC_PDM_DAT_SOC` | SOC-side mic data before series resistor |
| `MIC_PDM_DAT` | Connector-side mic data |
| `LCD_BLK_SOC` | SOC-side LCD backlight before series resistor |

## Human Review Checklist

- [ ] Board revision is printed on silkscreen.
- [ ] Connector pin 1 indicators are visible.
- [ ] Battery polarity is visible and unambiguous.
- [ ] Display connector order matches firmware pin definitions.
- [ ] Button labels match the firmware behavior.
- [ ] Mounting holes do not collide with battery or display flex/connector.
- [ ] USB-C access is not blocked by the enclosure.
- [ ] Test pads are reachable after assembly.
- [ ] Gerber preview was checked before fabrication.
- [ ] PCB source and manufacturing outputs are from the same release tag.
