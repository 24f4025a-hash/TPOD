# TPOD Android Architecture

## Runtime path

```text
M5StampS3 BAT microphone
  -> ADPCM audio over BLE
  -> Android native audio receiver
  -> local SenseVoice STT (English or Japanese)
  -> deterministic local task/date parser
  -> task store and Flutter UI
  -> TPODSHARD BLE payload
  -> TPOD round display
```

The same parser accepts text entered in the Flutter composer. Tasks remain on
the Android device and are synchronized to TPOD over Bluetooth Low Energy.
Web search is only launched when the input is explicitly recognized as a search
request.

## Language boundary

The selected `en` or `ja` language is stored in Android SharedPreferences.
Flutter receives it in the native snapshot and changes Material localization
and TPOD copy. Native Android changes the SenseVoice language, parser, waiting
message, and BLE screen state suffix.

The selection is therefore functional state, not only a translated theme.

## Privacy boundary

Speech-to-text and task parsing run locally. Normal task capture does not need
an API key or a cloud AI service. Explicit web searches leave the local device
through the user's browser/search provider.

The experimental LLM runtime from development builds is not part of this public
release because it was not stable enough for the contest build and its binary
dependency was not needed for the deterministic path.
