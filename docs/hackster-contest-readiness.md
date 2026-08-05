# M5Stack Global Innovation Contest 2026 Readiness

Checked against the official contest page on 2026-08-01:
<https://m5stack.com/global-innovation-contest-2026>

## Eligibility and required submission content

| Official requirement | TPOD status | Evidence or remaining action |
| --- | --- | --- |
| Use at least one M5Stack controller | Met | M5StampS3 BAT is the wearable's controller and handles audio capture, BLE, display, buttons, persistence, and battery operation. |
| Original project | Met | Individual project designed and integrated by the creator. |
| First published on Hackster in 2026 | Not yet met | Publish the Hackster project before the deadline; do not rely on GitHub publication alone. |
| Clear project description | Met in draft | `hackster-project-en.md` explains the problem, interaction, implementation, and outcome. |
| Video demo and/or photos | Met | Corrected 69-second English-subtitle video, real-device stills, app synchronization, internal hardware, assembly photos, architecture, and wiring diagrams are prepared. |
| Build instructions or GitHub repository | Met | The repository includes the code, hardware files, assembly guidance, diagrams, and explicit Rev.B limitations. The next PCB revision is future work, not a condition for documenting the working prototype. |
| Hardware list | Met | The article and prototype BOM list the controller, display, microphone, switches, battery, PCB, enclosure, and key reel. |
| Explain how the M5Stack controller is used | Met | Dedicated architecture and design-decision sections explain why M5StampS3 BAT is central. |
| Submit the official entry form | Not yet met | Complete the Google form after the Hackster URL is public. |

The official deadline is August 7, 2026 at 11:59 PM PST as written on the
contest page. Publish and submit earlier rather than depending on the final-day
timezone interpretation.

## Actions still needed before submission

### Required publication steps

1. Push the reviewed local article, media, diagram, documentation, firmware, and app
   changes to the public repository.
2. Fill Hackster's “Things used in this project” list; the Markdown BOM alone
   does not populate that field.
3. Upload the corrected subtitle video to YouTube and embed it in Hackster.
4. Publish the Hackster page and check it while logged out.
5. Submit the public Hackster URL through the official Google form.

### Future hardware-release work, not a contest-publication blocker

1. Correct the PDM microphone routing, generate matching Gerbers/BOM/CPL, and
   re-test audio before marking any later PCBA package order-ready. Until then,
   builders must make the microphone connector from the signal names in the
   wiring diagram; the original cable wire order cannot be used unchanged.
2. Confirm that the audited `mamamamam_clean_JLCPCB_mm.stl` candidate is the
   physical print used by the working TPOD, then give the enclosure parts final
   descriptive release names. Keep the current files labeled as candidates in
   the contest documentation.

### Strongly recommended for judging

1. A separate 20-40 second uncut demonstration as additional proof of the
   end-to-end flow. The 69-second edited main video is complete.
2. An annotated close-up of the three LCD retaining tabs, showing the key-reel
   hole direction and the two tabs that may be trimmed.
3. A Japanese Android screenshot to complement the English app footage.
4. A PCBA preview screenshot with private account/order details hidden.

The detailed shot list and video sequence are in `hackster-media-plan.md`.

### Useful but not a submission blocker

1. Controlled battery test conditions and measured runtime.
2. Editable KiCad schematic source; the current release has readable wiring and
   circuit documentation but no recovered `.kicad_sch` file.
3. Prebuilt Android APK and firmware binaries in a tagged GitHub release to
   reduce reproduction effort.
4. iPhone or web-companion support.
5. Exact manufacturer/model of the generic key reel.

## Judging-criteria coverage

| Judging area | Current strength | Main gap |
| --- | --- | --- |
| Creativity and originality | Strong | Show the pull/speak/return interaction visually. |
| Functionality and execution | Strong claim and working implementation | Add an uncut demo as direct evidence. |
| Documentation and presentation | Final English draft, real media, assembly photos, repository, and completed diagrams | Push the current local changes and keep the Rev.B/candidate-file labels prominent. |
| Impact and usefulness | Strong personal problem, daily use, and first purchaser | A short real-world use scene will make the impact immediately understandable. |

The Japanese app path has been tuned through repeated real-world use. English UI,
switching, and parser checks pass, but end-to-end spoken-English field testing is
less mature. The article now discloses this instead of presenting both language
paths as equally field-tested.

## Items resolved in this review

- Difficulty changed from Advanced to Intermediate for the reader's PCBA/STL
  reproduction path.
- System architecture and wiring diagrams added as Mermaid sources plus PNG/SVG
  exports.
- Current button GPIO behavior documented consistently.
- Rev.B microphone routing warning placed in the article, wiring diagram,
  manufacturing guide, and fabrication folder.
- PCBA ordering and STL-printing steps added without presenting the current
  Rev.B data as order-ready.
- LCD retaining-tab workaround and the creator-confirmed photographed assembly
  sequence are documented.
- Candidate STL and Blender source audited: the voxel-remeshed STL is watertight
  with five components; one enclosure-sized object in the editable Blender file
  remains non-manifold.
- Renamed candidate copies and checksums added without changing the original
  source files. Oriented bounds show no meaningful scale change from Blender to
  the voxel STL; the earlier apparent 1.7 mm difference was caused by rotation.
- Japanese/English maturity wording corrected.
- TPOD body and Android operation guides added to the final English article.
- English Hackster article rewritten around the finished video and real media.
- Hero, four-step interaction, synchronized screens, key-reel use, design,
  controller, internal-hardware, and five-step assembly images prepared.
- Creator-confirmed assembly order, M4 screw size, and microphone-connector
  warning added to the article and assembly guide.
- The latest Android development path was restored to the public source:
  SenseVoice performs offline recognition, deterministic rules handle clear
  input, and a local LLM in a dedicated Android process refines less structured
  input.

## Local verification on 2026-08-01

| Check | Result |
| --- | --- |
| `flutter analyze` | Pass, no issues |
| `flutter test` | Pass, including the English dogfood flow |
| `./gradlew :app:testDebugUnitTest` | Pass |
| `flutter build apk --debug` | Pass |
| Main PlatformIO contest environment | Pass |
| `git diff --check` | Pass |
| Local Markdown-link check | Pass |
| Basic secret/key filename and token-pattern scan | No tracked secret found; ignored Android `local.properties` remains local |

The aggregate Android command `./gradlew testDebugUnitTest` also tries to
compile the third-party `mobile_scanner` package's own test source and currently
fails there with a Kotlin API mismatch. The TPOD app-scoped unit-test task and
APK build pass. Do not use the aggregate dependency-test task as the release
gate unless that upstream test incompatibility is addressed.

## Final publication sequence

1. Review the prepared real media and corrected subtitle video in the
   `hackster-submission/` package.
2. Push the reviewed public-repository changes.
3. Create the Hackster project, complete its Things, Schematics, Code, and CAD
   fields/attachments, and publish it in 2026.
4. Check the public page while logged out: media, links, code, formatting, and
   downloadable files.
5. Submit the official contest form with the Hackster URL.
6. Save confirmation screenshots or email as proof of submission.
7. Correct the microphone routing in the later PCB revision before labeling a
   new PCBA package order-ready.
