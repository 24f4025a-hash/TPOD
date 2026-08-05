# TPOD Hackster Media Plan

This is the capture list for the English Hackster article. It prioritizes
evidence over decoration: every image should prove the device, explain the
build, or make the interaction easier to understand.

## Video

### Main edited video

- Length: 45–75 seconds.
- Use it as the first embedded video near the top of the story.
- Show the problem in one brief shot, then the complete pull/speak/confirm/return
  interaction.
- Include the Android task appearing and one physical-button operation.
- Use English captions; spoken Japanese is acceptable if the result and meaning
  are subtitled in English.
- Keep music below the live button, speech, and device sounds.

Suggested sequence:

1. TPOD worn at the waist.
2. A task comes to mind during a normal activity.
3. Pull TPOD from the key reel.
4. Hold the record button and speak one real task.
5. Show recording/processing feedback.
6. Show the task on TPOD and Android.
7. Operate or complete the task with a physical button.
8. Release TPOD and let the reel return it.
9. End card: `TPOD — Capture it before you forget it.`

### Separate uncut proof clip

- Length: 20–40 seconds.
- One continuous take with no hidden cut between recording and the task result.
- Keep enough of the Android screen and TPOD display in frame to prove
  synchronization.
- Embed it after the edited video or link it under “Working prototype.”
- Host the viewing copy on YouTube. Keep the original and edited master files in
  a private backup; do not commit large video files to GitHub.

## Still images and diagrams

| ID | Image | What it proves |
| --- | --- | --- |
| 01 | Hero: TPOD worn on a belt or bag, display on | Wearable form and finished quality |
| 02 | Round display showing a real task | Readable UI and product character |
| 03 | System architecture diagram | Division of work between TPOD and Android |
| 04 | Wiring diagram | Reproducibility and M5StampS3 BAT GPIO use |
| 05 | Open enclosure | Real internal integration, not a render |
| 06 | PCBA order preview with private data hidden | Matching Gerber/BOM/CPL and component orientation |
| 07 | Printed enclosure body and cover | Printable mechanical design and scale |
| 08 | Labeled parts laid out | Complete hardware set and scale |
| 09 | Electronics test or populated carrier PCB | Build process and functioning modules |
| 10 | Annotated LCD tabs and key-reel-hole direction | Exact fit adjustment without removing the wrong tab |
| 11 | Enclosure assembly sequence | Mechanical build order |
| 12 | Successful firmware upload plus ready screen | Firmware reproducibility |
| 13 | Android connection and English/Japanese screens | BLE companion and bilingual support |

Images 03 and 04 are generated from the Mermaid sources under
`docs/diagrams/`. Review their labels again after the microphone routing is
finalized.

## Usage explanation images

Create one four-frame image with short English labels:

1. `PULL` — draw TPOD from the reel.
2. `SPEAK` — hold the main button and say the task.
3. `CONFIRM` — the synchronized task appears.
4. `RETURN` — release the device.

Use real photographs rather than UI mockups. Keep the same camera position and
lighting across the four frames so the action reads immediately.

Place this sequence directly after the first explanation of the interaction. It
should supplement the edited video, not repeat every frame from it.

## Operation guides included in the final article

The final English article now includes both guides below. The device guide uses
the current firmware behavior, and the Android guide uses the visible controls
in the public Flutter source and finished demo footage.

### TPOD body operation

- Starting and ending voice capture.
- Reading and confirming the newly synchronized task.
- Moving through tasks with the physical buttons.
- Completing or deleting a task.
- Any reconnect, cancel, or recovery action that a normal user needs.
- One annotated device-screen photo for each state that is difficult to explain
  in text.

### Android companion operation

- Granting the required Android permissions.
- Connecting to TPOD over BLE.
- Switching between Japanese and English.
- Receiving and confirming a spoken task.
- Adding a task by text.
- Viewing, completing, editing, or deleting a task where supported.
- Screenshots from both Japanese and English modes, with private notifications
  and device identifiers hidden.

The edited video and extracted synchronization image provide the English app
evidence. A separate Japanese screenshot remains useful but is not required by
the official contest rules.

## Build-photo guidance

- Photograph the internals before closing the enclosure.
- Use a plain background and soft daylight or one diffused light.
- Include one scale reference, such as a hand, but keep rulers out of the hero
  photo.
- Avoid showing phone notifications, email addresses, BLE addresses, serial
  numbers, Wi-Fi names, API keys, shipping labels, or purchase details.
- Caption each image with what the reader should notice. Avoid captions such as
  “Figure 1” with no explanation.

## Recommended hosting

- Hackster: compressed article images and embedded YouTube videos.
- GitHub: diagrams, selected documentation images, and links to videos.
- Private backup: original photos, raw footage, project files, and full-quality
  video exports.
