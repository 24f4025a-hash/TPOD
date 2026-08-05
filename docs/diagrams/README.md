# TPOD diagrams

The Mermaid sources in this directory generate the architecture and wiring
images used by the Hackster article.

- `system-architecture.mmd`: end-to-end wearable/Android data flow
- `wiring-diagram.mmd`: current firmware GPIO assignment and power connections

The wiring diagram intentionally labels GPIO10 as the intended PDM clock and
GPIO11 as the intended PDM data input. The supplied Rev.B PCB manufacturing
snapshot crosses these microphone signals, so its warning must remain visible
until corrected fabrication files are released.

Render both diagrams with Mermaid CLI:

```sh
npx -y @mermaid-js/mermaid-cli \
  -i docs/diagrams/system-architecture.mmd \
  -o docs/assets/tpod-system-architecture.svg \
  -b white

npx -y @mermaid-js/mermaid-cli \
  -i docs/diagrams/wiring-diagram.mmd \
  -o docs/assets/tpod-wiring-diagram.svg \
  -b white
```
