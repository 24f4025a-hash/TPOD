# Schematic Source and Human Exports

Put editable schematic source files here.

Examples:

- KiCad: `.kicad_sch`
- Eagle: `.sch`
- PDF export for humans: `tpod-schematic-rX.Y.pdf`
- PNG/SVG page exports for GitHub viewing

## Required Human-Friendly Exports

Because raw schematics can be difficult to read in GitHub, each public hardware
release should include:

- A clean PDF export.
- One PNG/SVG per schematic page.
- Block/page names matching `hardware/electronics/circuit-readable.md`.
- Notes for any unverified or experimental parts of the circuit.

Recommended page split:

1. Power and battery
2. M5StampS3 BAT / ESP32 module
3. LCD connector
4. Buttons
5. PDM microphone
6. Test pads and debug

## Missing Source Note

The current PCB file references this sheet file:

```text
tpods_revB_SOCKETFIX_15P24_UNROUTED.kicad_sch
```

That file has not been found in the current workspace or the supplied JLCPCB
package. If it is recovered from an old thread or backup, place it here and
export human-readable PDF/PNG pages.
