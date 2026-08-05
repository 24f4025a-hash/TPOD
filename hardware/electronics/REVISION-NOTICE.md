# PCB Revision and Pin-Assignment Notice

## Included manufacturing snapshot

The files in this repository match the supplied JLCPCB package named
`調整版2_gerber_drill_jlc.zip` and the associated adjusted Rev.B KiCad PCB,
BOM, and CPL. SHA-256 hashes are recorded in `SHA256SUMS`.

The main nets encoded in this PCB snapshot include:

| Function | PCB net / GPIO |
| --- | --- |
| Main button | `SW_MAIN` / GPIO1 |
| Button A | `SW_A` / GPIO2 |
| Button B | `SW_B` / GPIO3 |
| LCD MOSI | `LCD_MOSI` / GPIO5 |
| LCD SCLK | `LCD_SCLK` / GPIO6 |
| LCD CS | `LCD_CS` / GPIO7 |
| LCD DC | `LCD_DC` / GPIO4 |
| LCD reset | `LCD_RST` / GPIO8 |
| LCD backlight | `LCD_BLK` / GPIO9 |
| PDM microphone clock | `MIC_PDM_CLK_SOC` / GPIO10 |
| PDM microphone data | `MIC_PDM_DAT_SOC` / GPIO11 |

## Current prototype button assignment

The currently implemented prototype firmware is
`m5stack-stamps3-bat-reconnect-sleep-fast-charge`. Its physical-button behavior
is the release reference:

- GPIO1: record; confirm deletion while in clear-task mode;
- GPIO3: move the clear-task selection down;
- GPIO2: enter clear-task mode; move the selection up; long-press to exit.

The build definitions for that environment are `BUTTON_PREV_PIN=1`,
`BUTTON_NEXT_PIN=3`, and `BUTTON_CLEAR_PIN=2`. Other diagnostic
and legacy environments retain older mappings and are not the contest release
reference.

## Microphone routing correction pending

The Rev.B manufacturing snapshot must not be treated as final for the PDM
microphone. The microphone clock/data lines were found to be reversed relative
to the intended module connection. The intended corrected PCB pin assignment is
not yet committed.

The GPIO10/GPIO11 table above records the labels in the included snapshot, not
approval to manufacture it unchanged. Correct the microphone routing, update
the PCB/Gerbers/BOM notes and firmware together, and re-test audio capture before
ordering the next board revision.

## Manufacturing status

This is prototype manufacturing data, not a production-certified reference
design. No editable KiCad schematic was present in the supplied JLCPCB folder;
the repository therefore includes the PCB source and readable reconstructed
circuit documentation. Review power, charging, battery protection, connector
orientation, clearances, and component substitutions independently.
