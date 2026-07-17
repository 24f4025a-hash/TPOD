# Safety Notes

TPOD is an experimental hardware and software project. Build and use it at your
own risk.

## Electrical Safety

- Verify wiring before connecting USB power or a battery.
- Use only batteries and chargers appropriate for the selected board and charge
  circuit.
- Do not leave early prototypes charging unattended.
- Stop using the device if the battery swells, overheats, smells unusual, leaks,
  or behaves abnormally.
- Confirm polarity before connecting LiPo batteries.
- Confirm current limits when powering from a PC USB port.

## Firmware and BLE

- Treat BLE payloads as untrusted input.
- Avoid sending private text over BLE unless you understand the pairing and
  transport behavior.
- Reset stored task data before giving a prototype to another person.

## Mechanical Safety

- Inspect 3D-printed enclosures for sharp edges, blocked vents, poor fit, and
  pressure on the battery.
- Do not compress, bend, puncture, or trap a LiPo battery inside a print.
- Use heat-resistant materials where the device can warm during charging.

## Compliance

Wireless, battery, charger, enclosure, and product-safety requirements vary by
country. Publishing source files does not mean a manufactured device is certified
for sale or use. Review local requirements such as radio, EMC, battery shipping,
and product-safety rules before distributing hardware.

## Release Labels

Use clear labels for hardware revisions:

- `experimental`: not validated; use for development only
- `prototype`: basic function checked; not production-ready
- `release candidate`: manufacturing files generated; validation in progress
- `released`: documented, reviewed, and matched to a public release tag
