# Manufacturing Notes

This document is the public handoff point for people who want to manufacture or
modify TPOD hardware.

## Electronics Release Package

Each electronics release should include:

- Editable schematic source
- Editable PCB layout source
- Gerber files
- Drill files
- BOM
- Pick-and-place / centroid file if relevant
- Assembly drawing or placement reference
- Hardware revision identifier
- Known issues and verification status

Place these files under `hardware/electronics/`.

Suggested structure:

```text
hardware/electronics/
├── README.md
├── schematic/
├── pcb/
├── fabrication/
│   ├── gerber/
│   └── drill/
├── assembly/
│   └── pick-and-place/
└── bom/
```

## Mechanical Release Package

Each mechanical release should include:

- Editable source files, such as `.blend`, `.step`, `.f3d`, or native CAD files
- Printable/export files, such as `.stl`
- Print orientation and material notes
- Tolerance notes
- Fastener and insert notes
- Photos or renders when available and redistributable

Place these files under `hardware/mechanical/`.

Suggested structure:

```text
hardware/mechanical/
├── README.md
├── source/
├── export/
│   └── stl/
└── notes/
```

## Versioning

Hardware release tags should identify both electronics and mechanical revisions:

```text
tpod-hw-r1.0-mech-r1.0
```

If firmware depends on a board revision, document the compatibility matrix in
the release notes.
