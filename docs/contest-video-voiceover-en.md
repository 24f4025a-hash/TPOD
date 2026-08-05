# TPOD Contest Video — English Voice-over

This is the English voice-over for the 45–75 second M5Stack contest video.
It is written for a natural, first-person delivery rather than a promotional
trailer voice. Use the exact English text below for generation.

## Intended edit

Start with the real pull-and-record action. Do not begin with a logo screen.
Keep the live button and device sounds audible during the first few seconds,
then bring the narration in. The current working cut already contains the
wearable demo, close views of TPOD, a Blender enclosure-design capture, KiCad
PCB views, and an exploded hardware view. Add a short real Android
synchronization shot before the hardware section.

Target running time: about 58–64 seconds, including natural pauses.

| Time | Picture | Voice-over |
| --- | --- | --- |
| 0:00–0:05 | TPOD worn at the waist; pull it from the reel and start recording. Keep live sound. | *(No narration.)* |
| 0:05–0:12 | Close device shot / task appearing. | I built T. P. O. D. for myself because I often forget a task before I have time to record it. |
| 0:12–0:20 | Brief phone-friction visual, or keep the close device shot with the text `NO PHONE. NO DISTRACTION.` | Opening a phone means unlocking it, finding the app, and letting another notification steal my attention. |
| 0:20–0:27 | Waist-to-hand motion and the button press. | So I made a dedicated wearable task device—one I can use without taking out or opening my phone. |
| 0:27–0:34 | Record animation / device in hand. | I pull it from the reel, hold the button, and speak. |
| 0:34–0:43 | **New footage:** Android app receives the task, then TPOD shows the result. | T. P. O. D. sends the audio to my Android app over Bluetooth. The phone processes it locally and turns it into a task. |
| 0:43–0:50 | TPOD UI and physical buttons. | The task syncs back to T. P. O. D., ready to read and manage with physical buttons. |
| 0:50–0:58 | Use the existing Blender enclosure-design capture first, then the KiCad PCB and exploded view. | I designed the enclosure in Blender and the custom carrier board in KiCad, around the M5Stack M5StampS3 BAT. |
| 0:58–1:03 | Finished device returns to the reel; clean title card. | T. P. O. D. Capture it before you forget it. |

## Voice-over text for ElevenLabs

Generate each numbered block as a separate audio file. Do not add any extra
intro, outro, music, room tone, or spoken section number.

### 01 — motivation

I built T. P. O. D. for myself because I often forget a task before I have time to record it.

### 02 — phone friction

Opening a phone means unlocking it, finding the app, and letting another notification steal my attention.

### 03 — the idea

So I made a dedicated wearable task device—one I can use without taking out or opening my phone.

### 04 — interaction

I pull it from the reel, hold the button, and speak.

### 05 — Android and local processing

T. P. O. D. sends the audio to my Android app over Bluetooth. The phone processes it locally and turns it into a task.

### 06 — physical confirmation

The task syncs back to T. P. O. D., ready to read and manage with physical buttons.

### 07 — build and closing

I designed the enclosure in Blender and the custom carrier board in KiCad, around the M5Stack M5StampS3 BAT.

T. P. O. D. Capture it before you forget it.

## ElevenLabs setup

- Use an English-native, neutral-accent narrator. The character should feel like
  a thoughtful young maker: clear, warm, conversational, and restrained. Avoid
  a deep movie-trailer voice, a news-anchor delivery, or exaggerated excitement.
- In the Voice Library, preview at least three voices before generating the
  full script. A Voice Design prompt can be: `A clear young adult narrator with
  a neutral English accent, warm and thoughtful, close-miked, natural pacing,
  quietly confident, not an advertisement.`
- Use the current highest-quality English-capable model. Start with the default
  quality model in Studio; if a take has unstable tone or pronunciation, retry
  that one paragraph with Multilingual v2 rather than regenerating everything.
- Starting voice settings: Stability **60**, Similarity/Clarity **80**,
  Style Exaggeration **0–5**, and speed **0.95×**. These are starting points,
  not requirements: retain a take only if it sounds natural when played against
  the picture.
- Keep all seven blocks on the same voice and settings. Use a short silent gap
  between sentences in the edit instead of inserting long punctuation into the
  text generator.
- Export each accepted take as **WAV, 48 kHz** at the highest available bit
  depth. Do not add background music, mastering, reverb, or an MP3 conversion.

ElevenLabs supports per-paragraph voice-setting overrides in Studio, so a weak
take can be regenerated independently. Its pronunciation editor can also make
aliases for project-specific names. [ElevenLabs Studio voice settings](https://help.elevenlabs.io/hc/en-us/articles/23370957112721-How-can-I-change-the-voice-and-settings-across-multiple-paragraphs-in-Studio)
and [the pronunciation editor](https://help.elevenlabs.io/hc/en-us/articles/37896325858065-How-do-I-use-the-Pronunciations-Editor-in-Studio)
describe those controls.

## Pronunciation dictionary

Add these aliases before generation and preview block 07 first.

| Written name | Expected spoken form |
| --- | --- |
| `TPOD` | `T P O D`, one letter at a time |
| `M5Stack` | `M five stack` |
| `M5StampS3 BAT` | `M five stamp S three bat` |
| `KiCad` | `key-cad` |

If the chosen voice does not use these pronunciations cleanly, use the
pronunciation editor rather than changing the official product names in the
captions.

## Files to send for edit

Name the completed files exactly as follows and keep them separate:

```text
01-motivation.wav
02-phone-friction.wav
03-the-idea.wav
04-interaction.wav
05-android-local-processing.wav
06-physical-confirmation.wav
07-build-and-closing.wav
```

Also send the new Android synchronization shot as a single continuous clip:

1. TPOD recording state or button press.
2. Android app showing the received task in English.
3. The same task visible on TPOD.

Use a simple, non-personal task such as `Buy printer paper tomorrow.` Hide
notifications, account names, Bluetooth addresses, and other personal data.

## On-screen text

Use only short English captions, set in one clean sans-serif style. Suggested
labels are:

```text
PULL. SPEAK. CONFIRM. RETURN.
LOCAL PROCESSING ON ANDROID
BLENDER — ENCLOSURE DESIGN
KICAD — CUSTOM CARRIER PCB
M5STACK M5STAMPS3 BAT
TPOD — CAPTURE IT BEFORE YOU FORGET IT.
```

Do not duplicate every spoken sentence as a subtitle. Subtitles should be
available for accessibility, but the design labels above should be sparse and
intentional.
