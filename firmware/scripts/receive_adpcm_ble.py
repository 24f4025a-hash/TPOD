#!/usr/bin/env python3
import argparse
import asyncio
import audioop
import math
import struct
import subprocess
import sys
import time
import wave
from pathlib import Path

from bleak import BleakClient, BleakScanner


DEFAULT_DEVICE_NAME = "M5STAMPS3BAT-ADPCM"
SERVICE_UUID = "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
RX_CHARACTERISTIC_UUID = "6e400002-b5a3-f393-e0a9-e50e24dcca9e"
TX_CHARACTERISTIC_UUID = "6e400003-b5a3-f393-e0a9-e50e24dcca9e"
MAGIC = b"ADP1"
VERSION = 1
TYPE_PONG = 0
TYPE_START = 1
TYPE_DATA = 2
TYPE_END = 3
COMMON = struct.Struct("<4sBBHHhBHB")
CONTROL_PAYLOAD = struct.Struct("<IHHI")
DEFAULT_SAMPLE_RATE = 16000
DEFAULT_BLOCK_SAMPLES = 456


async def find_device(name: str, address: str | None, timeout: float):
    if address:
        return await BleakScanner.find_device_by_address(address, timeout=timeout)
    return await BleakScanner.find_device_by_filter(
        lambda device, adv: device.name == name
        or adv.local_name == name
        or SERVICE_UUID.lower() in {uuid.lower() for uuid in (adv.service_uuids or [])},
        timeout=timeout,
    )


def clamp_i16(value: float) -> int:
    return max(-32768, min(32767, int(round(value))))


def meter(value: float, width: int = 32) -> str:
    filled = min(width, max(0, int(value * width)))
    return "#" * filled + "-" * (width - filled)


class AdpcmBleReceiver:
    def __init__(self, output_gain: float, end_grace: float):
        self.output_gain = output_gain
        self.end_grace = end_grace
        self.sample_rate = DEFAULT_SAMPLE_RATE
        self.expected_packets = None
        self.total_samples_hint = None
        self.duration_ms_hint = None
        self.block_samples_hint = DEFAULT_BLOCK_SAMPLES
        self.started = False
        self.done = asyncio.Event()
        self.pcm = []
        self.packet_count = 0
        self.missing_packets = 0
        self.last_seq = None
        self.de_emph_prev = 0.0
        self.lpf_prev = 0.0
        self.started_at = None
        self.ended_at = None
        self.finished_at = None
        self.end_seen = False
        self.finished = False
        self.finish_handle = None

    def reset(self):
        if self.finish_handle is not None:
            self.finish_handle.cancel()
            self.finish_handle = None
        self.started = True
        self.done.clear()
        self.pcm = []
        self.packet_count = 0
        self.missing_packets = 0
        self.last_seq = None
        self.de_emph_prev = 0.0
        self.lpf_prev = 0.0
        self.started_at = time.time()
        self.ended_at = None
        self.finished_at = None
        self.end_seen = False
        self.finished = False

    def append_silence_packets(self, packet_count: int):
        if packet_count <= 0:
            return
        self.missing_packets += packet_count
        self.pcm.extend([0] * (packet_count * self.block_samples_hint))

    def finish(self, force: bool = False):
        if self.finished:
            return
        if self.expected_packets is not None:
            received_through = (self.last_seq + 1) if self.last_seq is not None else 0
            complete = received_through >= self.expected_packets
            if not force and not complete:
                return
            trailing = max(0, self.expected_packets - received_through)
            self.append_silence_packets(trailing)
        self.finished = True
        self.finished_at = time.time()
        self.done.set()

    def handle_packet(self, data: bytearray):
        if len(data) < COMMON.size:
            return
        magic, packet_type, version, seq, sample_count, predictor, index, gain_q8, payload_len = COMMON.unpack(
            data[: COMMON.size]
        )
        if magic != MAGIC or version != VERSION:
            return
        header_payload_len = payload_len
        if packet_type == TYPE_DATA:
            payload_len = (sample_count + 1) // 2
        else:
            payload_len = header_payload_len
        payload = bytes(data[COMMON.size : COMMON.size + payload_len])

        if packet_type == TYPE_PONG:
            print("PONG from device")
            return

        if packet_type == TYPE_START:
            self.reset()
            self.sample_rate = sample_count or DEFAULT_SAMPLE_RATE
            if len(payload) >= CONTROL_PAYLOAD.size:
                total_samples, packet_count, block_samples, duration_ms = CONTROL_PAYLOAD.unpack(
                    payload[: CONTROL_PAYLOAD.size]
                )
                self.total_samples_hint = total_samples
                self.expected_packets = packet_count
                self.block_samples_hint = block_samples or self.block_samples_hint
                self.duration_ms_hint = duration_ms
            print(
                f"\nSTART: sample_rate={self.sample_rate} "
                f"packets={self.expected_packets} samples={self.total_samples_hint}"
            )
            return

        if packet_type == TYPE_DATA:
            if not self.started:
                self.reset()
            if self.last_seq is not None and seq != (self.last_seq + 1) & 0xFFFF:
                gap = (seq - self.last_seq - 1) & 0xFFFF
                self.append_silence_packets(gap)
            self.last_seq = seq
            self.packet_count += 1

            gain = max(1.0 / 256.0, gain_q8 / 256.0)
            if len(payload) < payload_len:
                print(f"\nSHORT PACKET seq={seq} expected={payload_len} got={len(payload)}")
            pcm_bytes, _state = audioop.adpcm2lin(payload, 2, (predictor, index))
            samples = struct.unpack("<" + "h" * (len(pcm_bytes) // 2), pcm_bytes)
            alpha_emph = 0.95
            alpha_lpf = 0.75
            abs_sum = 0.0
            peak = 0.0
            for sample in samples[:sample_count]:
                decoded = (sample / 32768.0) / gain
                de_emph = decoded + alpha_emph * self.de_emph_prev
                self.de_emph_prev = de_emph
                smoothed = alpha_lpf * de_emph + (1.0 - alpha_lpf) * self.lpf_prev
                self.lpf_prev = de_emph
                if abs(smoothed) < 0.0008:
                    smoothed = 0.0
                out = clamp_i16(smoothed * self.output_gain * 32767.0)
                self.pcm.append(out)
                mag = abs(out) / 32767.0
                abs_sum += mag * mag
                peak = max(peak, mag)

            if self.packet_count % 10 == 0:
                progress = ""
                if self.expected_packets:
                    progress = f" {self.packet_count}/{self.expected_packets}"
                rms = math.sqrt(abs_sum / max(1, len(samples)))
                print(f"\rDATA{progress} rms={rms:.3f} peak={peak:.3f} [{meter(min(1.0, rms / 0.25))}]", end="")
            if self.end_seen:
                self.finish(force=False)
            return

        if packet_type == TYPE_END:
            if len(payload) >= CONTROL_PAYLOAD.size:
                total_samples, packet_count, block_samples, duration_ms = CONTROL_PAYLOAD.unpack(
                    payload[: CONTROL_PAYLOAD.size]
                )
                self.total_samples_hint = total_samples
                self.expected_packets = packet_count
                self.block_samples_hint = block_samples or self.block_samples_hint
                self.duration_ms_hint = duration_ms
            self.end_seen = True
            self.ended_at = time.time()
            print("\nEND")
            self.finish(force=False)
            if not self.finished:
                print(f"Waiting {self.end_grace:.1f}s for late BLE packets...")
                loop = asyncio.get_running_loop()
                self.finish_handle = loop.call_later(self.end_grace, self.finish, True)

    def write_wav(self, out_path: Path):
        out_path.parent.mkdir(parents=True, exist_ok=True)
        packed = struct.pack("<" + "h" * len(self.pcm), *self.pcm) if self.pcm else b""
        with wave.open(str(out_path), "wb") as wav:
            wav.setnchannels(1)
            wav.setsampwidth(2)
            wav.setframerate(self.sample_rate)
            wav.writeframes(packed)

    def summary(self):
        duration = len(self.pcm) / float(self.sample_rate) if self.sample_rate else 0.0
        parts = [
            f"decoded={duration:.2f}s packets={self.packet_count} "
            f"expected={self.expected_packets} missing={self.missing_packets} samples={len(self.pcm)}"
        ]
        if self.duration_ms_hint is not None:
            device_duration = self.duration_ms_hint / 1000.0
            parts.append(f"device_recorded={device_duration:.2f}s")
            if duration > 0:
                ratio = device_duration / duration
                if ratio > 1.25:
                    parts.append(f"warning=device audio is {ratio:.1f}x longer than decoded WAV")
        if self.started_at is not None and self.finished_at is not None:
            transfer = max(0.001, self.finished_at - self.started_at)
            parts.append(f"transfer={transfer:.2f}s")
            if duration > 0:
                parts.append(f"speed={duration / transfer:.2f}x")
        return " ".join(parts)


async def run(args: argparse.Namespace) -> int:
    out_path = Path(args.out).expanduser().resolve()
    print(f"Scanning for {args.name!r}...")
    device = await find_device(args.name, args.address, args.scan_timeout)
    if device is None:
        print("Device not found. M5StampS3 BAT ADPCM firmware is advertising?", file=sys.stderr)
        return 1

    receiver = AdpcmBleReceiver(output_gain=args.output_gain, end_grace=args.end_grace)
    print(f"Connecting to {device.name or 'BLE device'} ({device.address})...")
    async with BleakClient(device) as client:
        if not client.is_connected:
            print("Connection failed.", file=sys.stderr)
            return 1
        try:
            await client.write_gatt_char(RX_CHARACTERISTIC_UUID, b"PING", response=False)
        except Exception:
            pass

        await client.start_notify(TX_CHARACTERISTIC_UUID, lambda _sender, data: receiver.handle_packet(data))
        print("Connected. ボタン1/2/3のどれかを長押しして録音し、離すとBLEで送信されます。")
        try:
            await asyncio.wait_for(receiver.done.wait(), timeout=args.timeout)
        except asyncio.TimeoutError:
            print("\nTimed out waiting for ADPCM audio. ボタンを長押ししてから離してください。", file=sys.stderr)
            return 2
        finally:
            await client.stop_notify(TX_CHARACTERISTIC_UUID)

    receiver.write_wav(out_path)
    print(f"Saved: {out_path}")
    print(receiver.summary())
    if args.open:
        subprocess.run(["open", str(out_path)], check=False)
    return 0


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Receive IMA ADPCM audio from M5StampS3 BAT over BLE.")
    parser.add_argument("--name", default=DEFAULT_DEVICE_NAME, help="BLE device name to scan for.")
    parser.add_argument("--address", help="BLE address/identifier. On macOS this is often a UUID.")
    parser.add_argument("--scan-timeout", type=float, default=15.0, help="Scan timeout in seconds.")
    parser.add_argument("--timeout", type=float, default=120.0, help="Seconds to wait for one recording.")
    parser.add_argument("--out", default="ble_adpcm_voice.wav", help="Decoded WAV output path.")
    parser.add_argument("--output-gain", type=float, default=8.0, help="Extra playback gain after ADPCM decode.")
    parser.add_argument("--end-grace", type=float, default=1.0, help="Seconds to wait for late DATA packets after END.")
    parser.add_argument("--open", action="store_true", help="Open the WAV after receiving.")
    return parser.parse_args()


if __name__ == "__main__":
    raise SystemExit(asyncio.run(run(parse_args())))
