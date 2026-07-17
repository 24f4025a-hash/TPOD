# TPOD Android App

Flutter UI with native Android BLE, recording, offline speech recognition, and
local English/Japanese task parsing.

## Language behavior

The header's `日` / `EN` button switches between English and Japanese. Android
persists the choice and applies it to:

- all TPOD UI labels, tooltips, dialogs, calendars, and accessibility copy;
- SenseVoice recognition (`en` or `ja`);
- English or Japanese local task/date parsing;
- TPOD BLE screen payloads (`write:en` or `write:ja`).

## Install the speech model

The multilingual SenseVoice int8 model is intentionally excluded from Git.
Install it from the official sherpa-onnx release:

```sh
./tool/install_sensevoice_model.sh
```

Upstream documentation:
<https://github.com/k2-fsa/sherpa-onnx>

## Build and test

```sh
flutter pub get
flutter analyze
flutter test
cd android
./gradlew :app:testDebugUnitTest
cd ..
flutter build apk --debug
```

Only arm64 Android devices are enabled in the current Gradle configuration.
The public version uses the deterministic offline parser; an unstable
experimental third-party LLM runtime is not included.
