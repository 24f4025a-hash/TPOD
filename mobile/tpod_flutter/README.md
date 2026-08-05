# TPOD Android App

Flutter UI with native Android BLE, recording, offline speech recognition, and
local English/Japanese task parsing with deterministic rules and an optional
on-device LLM refinement path.

## Language behavior

The header's `日` / `EN` button switches between English and Japanese. Android
persists the choice and applies it to:

- all TPOD UI labels, tooltips, dialogs, calendars, and accessibility copy;
- SenseVoice recognition (`en` or `ja`);
- English or Japanese local task/date parsing;
- TPOD BLE screen payloads (`write:en` or `write:ja`).
- the persistent TPOD body language command (`TPODLANG|en` or `TPODLANG|ja`).

## Install the speech model

The multilingual SenseVoice int8 model is intentionally excluded from Git.
Install it from the official sherpa-onnx release:

```sh
./tool/install_sensevoice_model.sh
```

Upstream documentation:
<https://github.com/k2-fsa/sherpa-onnx>

## Install the local LLM

The latest development path uses a Qwen2.5 0.5B Instruct GGUF model through the
llama.cpp Android runtime. The model is not committed because of its size and
must be installed separately:

```sh
./tool/install_local_llm_model.sh /path/to/qwen2.5-0.5b-instruct-q4_k_m.gguf
```

The app checks `/data/local/tmp/llm/tpod.gguf` and its app-specific internal and
external `llm/` directories. If no compatible model is available, it continues
to work with the deterministic local parser. Clear short tasks normally use the
fast rule path; the LLM refines less structured Japanese or English input.

## Build and test

```sh
flutter pub get
flutter analyze
flutter test
flutter test test/english_dogfood_test.dart
cd android
./gradlew :app:testDebugUnitTest
cd ..
flutter build apk --debug
```

The dogfood suite exercises an English text submission, EN → JA → EN switching,
English-only product copy, date/time parsing, memo/search routing, and BLE
language-command replacement while disconnected.

The Japanese mode has been tuned through repeated use by the Japanese-speaking
creator. English UI, language switching, and parser checks pass, but end-to-end
spoken English has had less real-world testing. English recognition, wording,
and task parsing will continue to be tested and refined.

Only arm64 Android devices are enabled in the current Gradle configuration.
The local LLM runs in a dedicated Android process with an eight-second request
timeout. If the model is missing, times out, or crashes, the task pipeline falls
back to deterministic local parsing.
