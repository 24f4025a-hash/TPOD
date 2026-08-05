# JLCPCB Manufacturing Package

> **Do not order this Rev.B snapshot unchanged.** The PDM microphone CLK/DATA
> routing needs correction and audio re-verification. This directory preserves
> the prototype manufacturing data for review and revision history.

This folder contains the current JLCPCB-oriented manufacturing package for the
revB socket-fix board.

Source package: local JLCPCB submission folder supplied by the maintainer.

Included:

- `gerber_drill_jlc_protel/`: Protel-named Gerber and drill files
- `../../../bom/bom_jlc.csv`: JLCPCB BOM
- `../../../assembly/pick-and-place/cpl_jlc.csv`: JLCPCB CPL / placement file
- `../../../pcb/tpods_revB_SOCKETFIX_15P24_ROUTED_BIGVIA_HOLECLR.kicad_pcb`: KiCad PCB
- `../../../pcb/tpods_revB_SOCKETFIX_15P24_ROUTED_BIGVIA_HOLECLR.kicad_pro`: KiCad project

The editable schematic source is not included yet. The PCB references
`tpods_revB_SOCKETFIX_15P24_UNROUTED.kicad_sch` as the original sheet file.

## Layer Files

| File | Layer |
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
| `TPODS_ADJ2.XLN` | Drill |

Before fabrication, preview the Gerbers in KiCad/Gerber viewer and confirm the
uploaded BOM/CPL orientation in JLCPCB's assembly viewer.
