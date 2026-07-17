#!/usr/bin/env python3
import argparse
import glob
import math
import struct
import sys
import time
import wave
from pathlib import Path

try:
    import serial
    from serial.tools import list_ports
except Exception as exc:
    print(f"pyserial is required: {exc}", file=sys.stderr)
    print("Run: python3 -m pip install -r requirements.txt", file=sys.stderr)
    raise SystemExit(2)


MAGIC = b"PDM1"
HEADER = struct.Struct("<4sHHIHH")
DEFAULT_BAUD = 921600
DEFAULT_SAMPLE_RATE = 16000


def auto_port() -> str:
    candidates = []
    for port in list_ports.comports():
        name = port.device or ""
        desc = f"{port.description or ''} {port.manufacturer or ''}".lower()
        if "usb" in name.lower() or "usb" in desc or "jtag" in desc or "serial" in desc:
            candidates.append(name)
    candidates.extend(glob.glob("/dev/cu.usbmodem*"))
    candidates.extend(glob.glob("/dev/tty.usbmodem*"))
    unique = []
    for item in candidates:
        if item and item not in unique:
            unique.append(item)
    if not unique:
        raise SystemExit("Serial port not found. Use --port /dev/cu.usbmodemXXX")
    return unique[0]


def read_exact(ser: serial.Serial, size: int) -> bytes:
    data = bytearray()
    deadline = time.time() + 2.0
    while len(data) < size:
        chunk = ser.read(size - len(data))
        if chunk:
            data.extend(chunk)
            deadline = time.time() + 2.0
        elif time.time() > deadline:
            raise TimeoutError(f"Timed out while reading {size} bytes")
    return bytes(data)


def sync_to_magic(ser: serial.Serial) -> bytes:
    window = bytearray()
    while True:
        byte = ser.read(1)
        if not byte:
            continue
        window += byte
        if len(window) > len(MAGIC):
            del window[0]
        if bytes(window) == MAGIC:
            return MAGIC


def meter(value: float, width: int = 36) -> str:
    filled = min(width, max(0, int(value * width)))
    return "#" * filled + "-" * (width - filled)


def main() -> int:
    parser = argparse.ArgumentParser(description="Receive PDM mic PCM from M5StampS3 BAT over USB serial.")
    parser.add_argument("--port", help="Serial port. If omitted, the first USB modem port is used.")
    parser.add_argument("--baud", type=int, default=DEFAULT_BAUD)
    parser.add_argument("--seconds", type=float, default=10.0, help="Capture duration.")
    parser.add_argument("--sample-rate", type=int, default=DEFAULT_SAMPLE_RATE)
    parser.add_argument("--out", default="pdm_mic_test.wav", help="WAV output path.")
    parser.add_argument("--meter-rms", type=float, default=2000.0, help="RMS value that fills the live meter.")
    args = parser.parse_args()

    port = args.port or auto_port()
    out_path = Path(args.out).expanduser().resolve()
    print(f"Opening {port} at {args.baud} baud")
    print(f"Saving {args.seconds:.1f}s to {out_path}")

    total_samples = 0
    next_print = time.time()
    started = time.time()

    with serial.Serial(port, args.baud, timeout=0.5) as ser, wave.open(str(out_path), "wb") as wav:
        ser.reset_input_buffer()
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(args.sample_rate)

        while time.time() - started < args.seconds:
            sync_to_magic(ser)
            rest = read_exact(ser, HEADER.size - 4)
            magic, count, seq, mcu_ms, rms, peak = HEADER.unpack(MAGIC + rest)
            if magic != MAGIC or count == 0 or count > 2048:
                continue
            pcm = read_exact(ser, count * 2)
            wav.writeframes(pcm)
            total_samples += count

            now = time.time()
            if now >= next_print:
                rms_norm = min(1.0, rms / max(1.0, args.meter_rms))
                peak_norm = min(1.0, peak / 32767.0)
                print(
                    f"\rseq={seq:05d} mcu={mcu_ms:08d}ms "
                    f"rms={rms:5d} peak={peak:5d} [{meter(rms_norm)}] peak={peak_norm:.2f}",
                    end="",
                    flush=True,
                )
                next_print = now + 0.10

    print(f"\nCaptured {total_samples / args.sample_rate:.2f}s audio: {out_path}")
    print("声を出したときに rms/peak とバーが大きく動けば、マイク入力とUSB転送はOKです。")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
