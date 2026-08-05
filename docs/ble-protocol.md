# TPOD BLE Protocol

TPOD uses a Nordic UART-style BLE service for app-to-device and device-to-app
messages.

## Device

| Item | Value |
| --- | --- |
| Primary device name | `M5STAMPS3BAT-ADPCM` |
| Legacy device name | `M5STAMPS3BAT-LCD` |
| Service UUID | `6e400001-b5a3-f393-e0a9-e50e24dcca9e` |
| RX characteristic | `6e400002-b5a3-f393-e0a9-e50e24dcca9e` |
| TX characteristic | `6e400003-b5a3-f393-e0a9-e50e24dcca9e` |

RX is written by the app. TX is indicated/notified by TPOD firmware.

## Display Payload

```text
TPODSHARD|state:lang|priority|deadline|status|task
```

Fields:

| Field | Example | Notes |
| --- | --- | --- |
| `state:lang` | `write:ja` | State plus `ja` or `en` |
| `priority` | `HIGH` | Optional |
| `deadline` | `今日` | Optional |
| `status` | `>ADDED TASK` | Console/status line |
| `task` | `牛乳を買う` | Task body; multiple tasks may use newlines |

The current PC bridge keeps payloads under about 360 bytes.

## Popup Payload

```text
TPODPOP|duration|text
```

Used for temporary confirmations, search snippets, or short notices.

## App-to-Device Controls

| Command | Purpose |
| --- | --- |
| `PING` | Keepalive; should not wake a sleeping display |
| `LCDRESET` | Soft display redraw/recovery |
| `BATREQ` | Request battery telemetry |
| `BATSYNC|pct=<0-100>` | App-corrected TPOD battery percentage |
| `TPODLANG|en` / `TPODLANG|ja` | Change and persist the device display language |
| `TPODSHARD|...` | Update main TPOD display |
| `TPODPOP|...` | Show transient popup |

Android sends `TPODLANG|...` whenever the user changes language, then sends a
full display snapshot. Firmware persists the language in NVS, so boot, waiting,
recording, analysis, error, and task status copy stays in that language after a
disconnect or restart. The older `state:lang` field remains supported for
backward compatibility.

## Device-to-App Messages

| Message | Purpose |
| --- | --- |
| `BAT|...` | Battery telemetry, including TPOD/body percentage and voltages when available |
| `SLEEP|ms=...|reason=...` | Reconnect-sleep hint for the app |
| `ADP1...` binary frames | ADPCM microphone audio stream |

## ADPCM Audio

`tpodshard.py` currently receives ADPCM voice packets with:

- Magic: `ADP1`
- Version: `1`
- Default sample rate: `16000`
- Default block samples: `456`

The app reassembles packets, fills missing packet gaps with silence, converts to
PCM float audio, and sends it through the same transcription pipeline as local
microphone recordings.
