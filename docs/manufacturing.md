# Manufacturing Notes

This document is the public handoff point for people who want to manufacture or
modify TPOD hardware.

## Current Manufacturing Status

The checked-in Rev.B package is a documented prototype snapshot, not the final
order-ready release. Its PDM microphone CLK/DATA routing needs correction and
audio re-verification. Do not send the current Rev.B package to fabrication
unchanged.

The order-ready release must place its Gerber ZIP, BOM, CPL, firmware
compatibility note, and enclosure files under one revision tag.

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

## PCBA Ordering Workflow

Once a corrected release is available:

1. Download the Gerber ZIP, BOM, and CPL from the same tagged release.
2. Upload the Gerber ZIP to the PCB manufacturer and enable assembly.
3. Upload the matching BOM and CPL without renaming reference designators.
4. Review board outline, layer count, assembly side, component placement,
   rotation, connector orientation, and every substitution.
5. Confirm the revision named in the order matches the firmware and enclosure
   compatibility notes.
6. Save a screenshot of the final preview for traceability, with personal and
   order information hidden.

Manufacturing services can change their user interfaces and available parts.
Treat the online preview as a final human review step rather than assuming an
accepted upload is correct.
