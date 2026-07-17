# Contributing

Thanks for helping improve TPOD.

## Scope

The public project is intended to cover:

- Mobile companion application
- ESP32 firmware
- Electronics and PCB design files
- Assembly, manufacturing, and safety documentation

## Before Sending Changes

- Keep generated files out of the repository.
- Do not commit API keys, tokens, `.env` files, personal logs, or private build
  artifacts.
- Update documentation when changing wiring, hardware behavior, BLE payloads,
  file formats, or setup steps.
- Include enough test/build notes for a maintainer to reproduce the change.

## Development Checks

Android app:

```bash
cd mobile/tpod_flutter
flutter analyze
flutter test
cd android && ./gradlew :app:testDebugUnitTest
```

Firmware:

```bash
cd firmware
platformio run -e m5stack-stamps3-bat-ble-adpcm-mic
```

Hardware:

- Export updated manufacturing files when source schematics or PCB layout change.
- Update the BOM when components, footprints, values, or suppliers change.
- Mark untested revisions clearly.

## Licensing

By contributing, you agree that your contribution is licensed under the license
that applies to the file or folder you modify, as described in
`LICENSES/README.md`.
