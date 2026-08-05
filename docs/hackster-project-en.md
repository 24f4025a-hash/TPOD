# TPOD: Capture It Before You Forget It

> Pull. Speak. Confirm. Return. TPOD is a wearable voice-task console built
> around the M5Stack M5StampS3 BAT.

## Hackster project fields

**Elevator pitch:**
A wearable M5StampS3 BAT console that turns a spoken thought into a synchronized
task before a phone can distract you.

**Difficulty:**
Intermediate when using an assembled PCBA and the supplied enclosure files.

**Estimated build time:**
About 3–5 hours after the PCBA and printed parts are ready. PCB assembly and
3D-printing lead times are not included.

**Repository:**
<https://github.com/24f4025a-hash/TPOD>

**Suggested tags:**
`m5stack`, `m5stamps3`, `esp32-s3`, `wearable`, `voice-interface`,
`offline-speech-recognition`, `assistive-technology`, `bluetooth`, `flutter`

![TPOD, a wearable voice task console](assets/tpod-hero.jpg)

## The problem I wanted to solve

I often lose a task in the few seconds it takes to save it. I take out my phone,
unlock it, find the right app—and the thought is gone. A notification can send
me somewhere else before I reach the input screen.

People can lose a task during the few seconds it takes to unlock a phone, open
an app, and enter it. TPOD removes those steps. Its main contribution is not
speech recognition by itself, but a dedicated device that minimizes the
friction between having a thought and finishing the record.

**TPOD removes every step it can between remembering a task and recording it.**

TPOD stays on a retractable key reel at my waist or on a bag, ready before the
thought disappears.

The interaction is deliberately short:

## Pull. Speak. Confirm. Return.

I pull TPOD toward me, hold the record button, speak, and release it. The Android
companion receives the audio over Bluetooth Low Energy, performs offline speech
recognition, organizes the result as a task, and sends it back. The task appears
on TPOD's round display. When I let go, the reel returns the device to the same
place.

![The four-step TPOD interaction](assets/tpod-pull-speak-confirm-return.jpg)

The phone still provides the heavier computation and storage. TPOD gives it a
focused physical interface for the moment of capture. I do not have to open the
phone, see its notifications, or navigate an app before speaking.

I use TPOD in daily life. It has substantially reduced how often I lose tasks,
and the dedicated display lets me confirm what was recorded without opening my
phone or drifting into social media and notifications.

The demonstration video shows the working path from the TPOD microphone to the
Android app and back to the wearable. It also shows phone-side task entry, the
key reel, and the Blender and KiCad design work. English subtitles are included.

### Why a dedicated device?

A phone already has a microphone, screen, Bluetooth, and task apps. The missing
feature was not computing power; it was a low-friction entrance.

A typical phone flow is: take out the phone, wake it, unlock it, find the app,
open the input view, then type or start dictation. TPOD reduces that to one
physical control and speech. Its buttons have fixed meanings, and its display is
reserved for tasks.

### A real-life quest console

I wanted task capture to feel like accepting a quest rather than filling in a
form. The round body, green terminal-style UI, pixel face, physical buttons, and
the gesture of drawing the device from a belt all support that feeling.

The appeal of fictional field terminals such as the Pip-Boy and iDroid was an
inspiration: a dedicated device with a clear role. TPOD is not a replica. Its
round, reel-mounted form and voice-to-task interaction were designed around
this real problem.

![A saved task on TPOD's round display](assets/tpod-display-task.jpg)

TPOD began with my own forgetfulness. The same interaction may also help people
who are easily interrupted or find conventional task entry tiring. I considered
memory and executive-function difficulties often discussed by people with ADHD,
but TPOD is not a medical device and does not diagnose or treat ADHD.

## What the prototype does

TPOD is more than a development board in a case. The M5StampS3 BAT, custom PCB,
round LCD, PDM microphone, battery, three physical buttons, 3D-printed
enclosure, embedded firmware, and Android app work together as one daily-use
system.

The working prototype demonstrates:

- voice capture from the PDM microphone inside TPOD;
- ADPCM audio transfer to Android over BLE;
- offline Japanese and English speech recognition on the phone;
- local task, date, and intent parsing with rules and an on-device LLM;
- task synchronization back to the round display;
- text task entry and task management from Android;
- physical task selection and deletion;
- retained display state after disconnect or restart; and
- wearable use from a belt or bag with a retractable key reel.

![The same task synchronized between TPOD and Android](assets/tpod-android-sync.jpg)

## How it works

![TPOD system architecture](assets/tpod-system-architecture.png)

The M5StampS3 BAT is the controller inside the wearable. It captures the PDM
microphone, encodes audio, manages BLE transport, drives the 240 × 240 GC9A01
display, reads the three buttons, retains the visible task state, and provides
battery operation.

The Android companion uses Flutter for the interface and Kotlin for the native
audio, BLE, recognition, and task pipeline. Speech recognition runs locally with
Sherpa-onnx and the multilingual SenseVoice int8 model:

`sherpa-onnx-sense-voice-zh-en-ja-ko-yue-int8-2024-07-17`

The recognized text is processed on the phone. Deterministic local rules handle
short, clear phrases quickly, while a local LLM refines less structured Japanese
or English speech into a concise task and separates any stated date or time. The
development build is configured for Qwen2.5 0.5B Instruct in GGUF format through
a llama.cpp-based Android runtime. This voice-to-task path runs on-device and
does not require a cloud service.

TPOD uses a Nordic UART-style BLE service. Microphone audio is sampled at 16 kHz
and sent as ADPCM frames. Android sends the visible state back in a compact text
payload:

```text
TPODSHARD|state:lang|priority|deadline|status|task
```

For example:

```text
TPODSHARD|write:en||Today|>ADDED TASK|Buy milk
TPODSHARD|write:ja||今日|>ADDED TASK|牛乳を買う
```

## Hardware

![The hardware integrated inside TPOD](assets/tpod-open-enclosure.jpg)

### Main parts

| Qty. | Part | Purpose |
| ---: | --- | --- |
| 1 | M5Stack M5StampS3 BAT | ESP32-S3 controller, BLE, USB, battery support |
| 1 | 1.28-inch 240 × 240 GC9A01 SPI TFT | Round task display |
| 1 | PDM microphone module | Voice capture |
| 3 | Momentary tactile switches | Record and task controls |
| 1 | 3.7 V 800 mAh / 2.96 Wh LiPo | Portable power |
| 1 | TPOD Rev.B carrier PCB | Connects the controller and peripherals |
| 1 set | SLS nylon enclosure and buttons | Wearable body |
| As required | M4 screws | Carrier-PCB and side closure fasteners |
| 1 | Retractable key reel | Fixed access from a belt or bag |

The M4 screw length depends on the printed enclosure and mounting position. Use
a length that engages securely without reaching the display, battery, PCB
traces, or wiring.

### Current GPIO assignment

| Function | M5StampS3 BAT GPIO |
| --- | ---: |
| LCD MOSI | 5 |
| LCD SCLK | 6 |
| LCD CS | 7 |
| LCD DC | 4 |
| LCD reset | 8 |
| LCD backlight | 9 |
| Main / record button | 1 |
| Down / next button | 3 |
| Up / mode button | 2 |
| PDM microphone clock | 10 |
| PDM microphone data | 11 |

Buttons connect between their GPIO and ground; the firmware enables pull-ups.
The display runs at 3.3 V in this prototype.

![TPOD wiring diagram](assets/tpod-wiring-diagram.png)

> **Rev.B microphone warning:** the microphone cable cannot be connected by
> copying its original wire order. Build the connector by checking CLK, DATA,
> power, and ground against the wiring diagram. The released Rev.B manufacturing
> snapshot also has a known PDM CLK/DATA routing reversal. Verify the PCB and
> firmware together before ordering or powering another build. I plan to correct
> this in the next hardware revision.

![The enclosure and carrier PCB were designed together](assets/tpod-design-blender-kicad.jpg)

The repository contains KiCad PCB files, Gerber and drill files, BOM and
pick-and-place data, the editable Blender candidate, the voxel-remeshed printable
STL candidate, firmware, Android source, and revision notes. The current
fabrication snapshot documents the working prototype but is not labeled as an
order-ready corrected revision because of the microphone issue above.

## Build instructions

### 1. Prepare one matching file set

Download the enclosure, electronics, firmware, and assembly notes from the same
repository revision. Do not mix fabrication files from different PCB revisions.
For a new PCBA order, wait for or create the corrected microphone-routing
revision and verify it before marking the release order-ready.

### 2. Print the enclosure

Print the supplied STL at 100% scale. The working enclosure was manufactured in
SLS nylon. Remove loose powder or supports and smooth only sharp edges. Test the
buttons, LCD, USB opening, microphone opening, and key-reel hole before fitting
electronics.

The LCD opening has three retaining tabs. Test-fit the LCD without forcing it.
If it is too tight, find the enclosure hole used for the key reel and keep the
tab pointing toward that hole. Carefully trim only the other two tabs. After
checking display orientation and cable clearance, use a very small amount of
cyanoacrylate or another plastic-compatible adhesive at the outer rim. Keep
adhesive and fumes away from the display surface and flex cable.

### 3. Assemble the device

![TPOD assembly overview](assets/tpod-assembly-steps.jpg)

1. Insert the M5StampS3 BAT into the carrier PCB sockets in the orientation shown
   by the board documentation.
2. Place the three printed button pieces into their side openings. Seat the LCD
   in the front enclosure and check that every button moves freely.
3. Make the display, microphone, and power connectors. The microphone's original
   cable order is not plug-compatible: follow the wiring diagram and verify CLK,
   DATA, power, and ground with a meter before power-up. Do not copy wire colors
   from the photograph.
4. Connect the battery and arrange the wires so they are not pinched, pulled
   across sharp edges, or trapped under the PCB.
5. Place the carrier PCB into the enclosure and fasten it with M4 screws. Choose
   safe screw lengths and tighten only enough to hold the board without flexing
   it.
6. Close the enclosure and secure the side with the M4 screw. Confirm that the
   battery and wiring cannot contact or be damaged by the screw.
7. Attach the retractable key reel and check the attachment under gentle load
   before wearing TPOD.

Early LiPo prototypes should not be charged unattended. Stop using a cell that
swells, overheats, leaks, smells unusual, or has damaged insulation.

### 4. Flash the firmware

Install PlatformIO, open the repository's `firmware` directory, and run:

```sh
cd firmware
platformio run -e m5stack-stamps3-bat-reconnect-sleep-fast-charge
platformio run -e m5stack-stamps3-bat-reconnect-sleep-fast-charge -t upload
```

After boot, TPOD displays its ready screen and advertises as
`M5STAMPS3BAT-ADPCM`.

### 5. Build the Android companion

Install Flutter and an Android SDK, then run:

```sh
cd mobile/tpod_flutter
./tool/install_sensevoice_model.sh
flutter pub get
flutter analyze
flutter test
flutter build apk --debug
```

Install the APK on an arm64 Android device and grant microphone, Bluetooth, and
nearby-device permissions.

This command produces a debug-signed APK for testing. Configure your own secure
Android signing key before distributing a release build.

The local LLM model is installed separately because it is too large to keep in
the application repository. Place a compatible Qwen2.5 0.5B Instruct GGUF model
at the path documented by the Android setup notes before testing LLM refinement.
If the model is unavailable, TPOD falls back to its deterministic local parser.

```sh
./tool/install_local_llm_model.sh \
  /path/to/qwen2.5-0.5b-instruct-q4_k_m.gguf
```

### 6. Pair and use TPOD

1. Hold all three TPOD buttons to show the pairing QR code.
2. In the Android app, open the QR pairing control and scan the code.
3. If TPOD is asleep, press and release any button once to wake it.
4. Hold the main button, speak a short task, and release it. TPOD shows the
   recording and sending states while Android processes the audio.
5. Confirm that the new task appears in both places.
6. To remove a task on TPOD, enter clear/select mode with the mode button, move
   through the task list with the navigation buttons, and press the main button
   to confirm. Hold the mode button to cancel.

In the app, the language button switches between Japanese and English and saves
the selection. The microphone button records from the phone, while typing in the
composer adds a task as text. Tasks can be edited or deleted from the list, and
the pairing and reconnect controls are in the header.

## Design decisions and lessons

![M5StampS3 BAT at the center of the carrier PCB](assets/tpod-m5stamps3-bat.jpg)

My first PCB concept tried to handle the display, controls, microphone, wireless
communication, charging, and power management from scratch. That was too much to
validate safely as a first hardware project. M5StampS3 BAT gave me a tested
ESP32-S3 controller, BLE, USB programming, and battery support in a compact form.
I could focus the custom PCB on integration and the enclosure on the interaction.

The key reel is not decoration. It keeps TPOD in a known location, removes the
search through a pocket or bag, and returns the device after capture.

![TPOD worn from a belt or bag](assets/tpod-key-reel-wearable.jpg)

I also learned that a convincing 3D preview does not guarantee a correct part.
Connector pitch, pin order, pad geometry, cable direction, enclosure tolerances,
and screw depth all need separate checks. Small diagnostic firmware and physical
test pieces were more useful than debugging the whole system at once.

AI tools, especially Codex, helped with firmware and Android iteration, code
explanations, diagnostic tests, and documentation. Measurements, soldering,
assembly, failure analysis, and final verification were done against the real
hardware. The working device—not a generated preview—decided what was true.

## Current status

I designed and built TPOD over roughly four months as a 20-year-old biology
student in Japan. I had Blender and 3D-printing experience, but I was not an
electronics or software engineer when I began.

The Japanese app path has been refined through repeated daily use. English UI,
language switching, recognition configuration, and parser tests pass, but spoken
English has had less field testing, so I will continue testing and refining it.

The 3.7 V 800 mAh prototype lasts more than a day in my typical use. This is an
observed usage result, not yet a controlled battery benchmark. The next hardware
revision will correct the microphone routing and turn the current manufacturing
snapshot into a simpler reproduction path.

TPOD has also moved beyond a demonstration-only prototype: I have already sold
the device. My own real-world use continues to inform the next hardware and
software revisions.

TPOD is not trying to become the most feature-rich task manager. It is trying to
be the closest place for a thought to land.

## Contact

For TPOD development updates, follow [@mobuosub on X](https://x.com/mobuosub).
For project inquiries, contact <kakerutakahashi261@gmail.com>.

**TPOD — Capture it before you forget it.**

## 日本語

TPODは、思いついたタスクを忘れる前に、腰やバッグから引き抜いて音声で記録する
ウェアラブル端末です。日本語版の説明は公開リポジトリの
[`docs/README.ja.md`](README.ja.md)に掲載しています。
