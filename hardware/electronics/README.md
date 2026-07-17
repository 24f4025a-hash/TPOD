# TPOD Electronics

Public electronics source and manufacturing files live here.

Current readable docs:

- `circuit-readable.md`: human-readable circuit/block notes
- `board-map.md`: connector pin maps and major placement coordinates
- `pcb-notes.md`: PCB layout and review notes
- `bom/tpod-prototype-bom.csv`: prototype BOM starter
- `bom/bom_jlc.csv`: JLCPCB assembly BOM for the current revB package
- `assembly/pick-and-place/cpl_jlc.csv`: JLCPCB placement/CPL for the current revB package
- `pcb/tpods_revB_SOCKETFIX_15P24_ROUTED_BIGVIA_HOLECLR.kicad_pcb`: editable PCB source
- `pcb/tpods_revB_SOCKETFIX_15P24_ROUTED_BIGVIA_HOLECLR.kicad_pro`: KiCad project file
- `fabrication/jlcpcb/gerber_drill_jlc_protel/`: JLCPCB Gerber/drill package

Schematic status:

- The editable `.kicad_sch` file is not present yet.
- The PCB references `tpods_revB_SOCKETFIX_15P24_UNROUTED.kicad_sch` as its
  original sheet file. If found, place it under `schematic/`.

Recommended structure:

```text
hardware/electronics/
├── schematic/
├── pcb/
├── fabrication/
│   ├── gerber/
│   └── drill/
├── assembly/
│   └── pick-and-place/
└── bom/
```

## Release Requirements

Before publishing an electronics revision:

- Include editable schematic and PCB source files.
- Include manufacturing exports matched to the same revision.
- Include a BOM with quantities, values, footprints, and part notes.
- Mark the revision and validation status.
- Document battery, charging, USB power, and radio-related risks.

Default license: CERN-OHL-P-2.0, unless a file states otherwise.
