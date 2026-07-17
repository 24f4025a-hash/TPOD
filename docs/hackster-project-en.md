# TPOD: Capture Tasks Before They Disappear

> A wearable voice task device built around the M5Stack M5StampS3 BAT. Pull it
> from your belt, speak, confirm the task, and let the key reel return it.

## Hackster Project Fields

**Title**

TPOD: Capture Tasks Before They Disappear

**Elevator pitch**

A wearable M5StampS3 BAT device that captures a spoken task before a phone can
distract you.

**One-line description**

Pull. Speak. Confirm. Return. TPOD turns fleeting thoughts into visible tasks
without opening a phone.

**Difficulty**

Advanced

**Estimated build time**

Two weekends for an electronics prototype; longer for the custom PCB and
enclosure.

**Suggested tags**

`m5stack`, `m5stamps3`, `esp32-s3`, `wearable`, `voice-interface`, `offline-ai`,
`assistive-technology`, `task-management`, `bluetooth`, `flutter`

**Repository**

`[PUBLIC GITHUB URL — ADD AFTER THE CLEAN PUBLIC RELEASE]`

**License**

Software: MIT. Hardware design: CERN-OHL-P-2.0. Documentation: CC BY 4.0.

---

## Story

### Record it faster than you can forget it

There are many excellent task apps, but the hardest part is often getting a
thought into one.

To record a new task on a phone, I need to take it out, wake it, unlock it, find
the right app, and open the input screen. Sometimes the thought is already gone
by then. Sometimes a notification or another app steals my attention first.

I experience this problem often. “I will enter it later” usually means that I
will not remember it later. I have even forgotten an idea while reaching for my
phone.

That is why I built TPOD: a dedicated wearable entrance to my task list.

`[PHOTO 01 — HERO: TPOD attached to a belt or bag with the display on]`

TPOD is designed around one short physical sequence:

## Pull. Speak. Confirm. Return.

The device hangs from a belt or bag on a retractable key reel. When a task comes
to mind, I pull TPOD toward me, press the record button, and speak. The companion
app transcribes the audio and converts it into a concise task. The result is sent
back over Bluetooth Low Energy and appears on TPOD's round display. When I let
go, the reel returns the device to the same place.

There is no home screen, social feed, news alert, or unrelated notification in
the way.

TPOD is not meant to replace a smartphone. It separates the one interaction a
phone is often bad at: capturing a fragile thought at the moment it appears.

`[VIDEO 01 — 20–40 second uncut demo: pull, record, speak, task appears, return]`

### Why a dedicated device?

A smartphone already has a microphone, a screen, Bluetooth, and task apps. The
missing feature is not computing power. The problem is interaction friction and
attention switching.

A typical phone flow is:

1. Take out the phone.
2. Wake the screen.
3. Unlock it.
4. Find the task app.
5. Open the input view.
6. Type or start dictation.

TPOD reduces this to pulling the device, pressing one physical control, and
speaking.

Limiting the device is the point. Its controls have fixed meanings, and its
screen shows tasks instead of competing for attention.

### A quest device for everyday life

I also wanted task capture to feel less administrative. TPOD uses a round body,
a green monochrome-style interface, a pixel face, physical buttons, and the
gesture of drawing a device from a belt. It feels closer to accepting a quest
than filling in a form.

Completing a task is also physical: select it on the device and press a button.
That small amount of tactile feedback gives the action a clear ending.

`[PHOTO 02 — close view of the round UI showing a real task]`

### Who it is for

TPOD began with my own forgetfulness, but the design may also help people who
are easily interrupted or who find conventional task entry tiring. I considered
the kinds of memory and executive-function difficulties often discussed by
people with ADHD while designing the interaction.

TPOD is not a medical device and does not diagnose or treat ADHD. It is a
practical tool for externalizing a thought before it disappears.

---

## How It Works

```text
voice
  ↓
M5StampS3 BAT + PDM microphone
  ↓  BLE ADPCM audio
Android companion
  ├─ offline speech recognition
  ├─ local task/intent parsing
  └─ task storage
  ↓  BLE task payload
TPOD round display + physical controls
```

The M5StampS3 BAT is the center of the wearable. It handles microphone capture,
ADPCM encoding, BLE transport, the GC9A01 display, three buttons, persistent
display state, and battery operation.

The Android companion is written with Flutter plus native Kotlin services. In
the tested mobile path, speech recognition and task parsing run on the phone.
Short, clear requests use a local fast path. An optional on-device LLM path is
being evaluated, but it is not required for the demonstrated task-capture flow.

The desktop companion provides a second local workflow on macOS and Windows. It
uses Sherpa-onnx for speech recognition, supports Japanese and English, and can
use a local Ollama model for task interpretation.

### BLE protocol

TPOD uses a Nordic UART-style BLE service. The device streams 16 kHz microphone
audio as ADPCM frames to reduce transfer size. The app sends the visible task
state back in a compact text payload:

```text
TPODSHARD|state:lang|priority|deadline|status|task
```

Examples:

```text
TPODSHARD|write:en||Today|>ADDED TASK|Buy milk
TPODSHARD|write:ja||今日|>ADDED TASK|牛乳を買う
```

The last task display is retained on the device so that the screen remains
useful after a BLE disconnect or restart.

`[IMAGE 03 — clean architecture diagram]`

---

## Hardware

### Main parts

| Quantity | Part | Purpose |
| ---: | --- | --- |
| 1 | M5Stack M5StampS3 BAT | ESP32-S3 controller, BLE, USB, and battery power management |
| 1 | 1.28-inch 240 × 240 GC9A01 SPI TFT | Round task display |
| 1 | PDM microphone module | Voice capture |
| 3 | Momentary tactile switches | Record, select, complete/delete |
| 1 | 3.7 V 600 mAh LiPo battery | Portable power |
| 1 | TPOD revB custom carrier PCB | Integrates the controller and peripherals |
| 1 | 3D-printed enclosure | Wearable round body |
| 1 | Retractable key reel | Fixed, fast access from a belt or bag |

For a first reproduction, the custom PCB can be replaced with a breadboard and
jumper wires.

### Pin map

| Function | M5StampS3 BAT GPIO |
| --- | ---: |
| LCD MOSI | 5 |
| LCD SCLK | 6 |
| LCD CS | 7 |
| LCD DC | 4 |
| LCD reset | 8 |
| LCD backlight | 9 |
| Main button | 1 |
| Down/next button | 2 |
| Up/mode button | 3 |
| PDM microphone clock | 10 |
| PDM microphone data | 11 |

Buttons connect between their GPIO and ground. The firmware uses pull-ups. The
LCD is powered at 3.3 V in this prototype.

`[IMAGE 04 — readable wiring diagram or schematic export]`

`[PHOTO 05 — open enclosure showing the M5StampS3 BAT, PCB, battery, display, and microphone]`

---

## Build Instructions

### 1. Build the electronics prototype

Connect the GC9A01 display, three buttons, and PDM microphone according to the
pin map above. Check all wiring before connecting USB or the battery. Confirm
the polarity and connector wiring of the LiPo pack.

Start on USB power. Test the display and microphone separately before assembling
the enclosure.

### 2. Flash the TPOD firmware

Install PlatformIO, open the `tpodesp32` directory from the public repository,
and build the main BLE microphone environment:

```sh
cd tpodesp32
platformio run -e m5stack-stamps3-bat-ble-adpcm-mic
platformio run -e m5stack-stamps3-bat-ble-adpcm-mic -t upload
```

After boot, the display should show the TPOD ready screen and advertise as
`M5STAMPS3BAT-ADPCM`.

### 3. Build the Android companion

Install Flutter and an Android SDK, then build the app from its public source:

```sh
cd mobile/tpod_flutter
flutter pub get
flutter analyze
flutter test
flutter build apk --release
```

Install the APK on an Android device and grant the requested nearby-device and
microphone permissions. Pair TPOD from the connection screen.

The first public app release is planned with Japanese and English UI/task modes.
Replace this sentence with tested behavior and screenshots before publishing the
Hackster entry.

### 4. Test the end-to-end flow

1. Confirm that TPOD and the Android app are connected.
2. Press the main button on TPOD.
3. Speak one short task.
4. Confirm the transcript in the app if necessary.
5. Verify that the task appears both in the app and on TPOD.
6. Select and complete/delete the task with the physical buttons.
7. Disconnect Bluetooth and restart TPOD to verify that the last display state
   is retained.

### 5. Assemble the wearable

Place the display, PCB, microphone, and battery in the enclosure without
pinching the battery or blocking the microphone. Remove sharp print edges. Attach
the enclosure to a retractable key reel and confirm that the cable and mount can
support the device during normal movement.

Early LiPo prototypes should not be charged unattended. Stop using a battery
that swells, overheats, leaks, smells unusual, or has damaged insulation.

---

## Design Decisions

### M5StampS3 BAT as the core

The M5StampS3 BAT made it possible to keep the device small while combining an
ESP32-S3, BLE, USB programming, and battery support. Its exposed GPIOs cover the
round SPI display, PDM microphone, and three controls without needing a larger
controller enclosure.

### Physical controls instead of a touch screen

Each button has a narrow purpose, making the interface usable by feel. A touch
screen would add flexibility, but it would also make the interaction less
predictable and consume more of the small round display.

### The key reel is part of the interface

The reel is not decoration. It removes the search through a pocket or bag, keeps
the device in a known location, and automatically returns TPOD when the capture
is finished.

### Local-first processing

Keeping speech and task parsing on the user's phone or computer reduces
dependence on network availability and avoids sending every spoken thought to a
cloud service. The exact model path differs between the Android and desktop
companions, so the public documentation describes each separately.

---

## What I Built

TPOD was designed and built as an individual project by a 20-year-old university
student in Japan. I developed the custom PCB, enclosure, embedded firmware,
Flutter/Kotlin Android companion, BLE/audio protocol, desktop companion, local
speech pipeline, and task interface as one system.

The project exists because this is a problem I encounter every day. That made
details such as access time, button placement, screen hierarchy, and the key
reel just as important as the speech model or PCB.

---

## Current Status and Next Steps

The working prototype demonstrates voice capture from the wearable, BLE audio
transfer, local transcription and parsing, task synchronization, the round task
UI, physical task controls, and retained display state. The power design targets
more than one day of typical use; the final entry will state the measured result
and test conditions instead of relying on the design target.

Before publishing, insert the measured battery test conditions and result here:

`[BATTERY TEST — firmware revision, battery capacity, usage pattern, elapsed time, remaining percentage]`

Next steps include completing the bilingual Android release, publishing the
clean reproducible source package, improving enclosure build documentation, and
continuing to reduce capture latency.

TPOD is not trying to become the most feature-rich task manager. It is trying to
be the closest place for a thought to land.

**TPOD — Capture it before you forget it.**

---

## 日本語

TPODは、思いついたタスクを忘れる前に音声で記録するためのウェアラブル端末です。
腰やバッグから引き抜き、話し、確認し、手を離せばキーリールで元に戻ります。日本語の
詳しいストーリーと製作手順は、公開リポジトリの日本語版ドキュメントを参照してください。
