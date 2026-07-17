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

## Later firmware changes

Some PlatformIO environments later swapped the two secondary button roles:

- earlier mapping: next GPIO2, clear/previous GPIO3;
- later mapping: next GPIO3, clear/previous GPIO2.

This is a logical assignment change, not proof that the PCB copper changed.
Choose the environment that matches the physical button positions and expected
UI behavior. Confirm every other pin against `platformio.ini`, the PCB nets,
and the assembled unit before manufacturing.

## Manufacturing status

This is prototype manufacturing data, not a production-certified reference
design. No editable KiCad schematic was present in the supplied JLCPCB folder;
the repository therefore includes the PCB source and readable reconstructed
circuit documentation. Review power, charging, battery protection, connector
orientation, clearances, and component substitutions independently.
