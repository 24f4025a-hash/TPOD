#!/usr/bin/env python3
import argparse
import asyncio
import sys

from bleak import BleakClient, BleakScanner


DEFAULT_DEVICE_NAME = "M5STAMPS3BAT-LCD"
SERVICE_UUID = "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
RX_CHARACTERISTIC_UUID = "6e400002-b5a3-f393-e0a9-e50e24dcca9e"
MAX_PAYLOAD_BYTES = 360
DEFAULT_POST_WRITE_DELAY = 0.25


async def find_device(name: str, address: str | None, timeout: float):
    if address:
        return await BleakScanner.find_device_by_address(address, timeout=timeout)

    return await BleakScanner.find_device_by_filter(
        lambda device, adv: device.name == name
        or adv.local_name == name
        or SERVICE_UUID.lower() in {uuid.lower() for uuid in (adv.service_uuids or [])},
        timeout=timeout,
    )


def encode_payload(text: str) -> bytes:
    payload = bytearray()
    for char in text:
        encoded = char.encode("utf-8")
        if len(payload) + len(encoded) > MAX_PAYLOAD_BYTES:
            break
        payload.extend(encoded)
    return bytes(payload)


async def send_once(client: BleakClient, text: str, response: bool, post_write_delay: float) -> None:
    await client.write_gatt_char(RX_CHARACTERISTIC_UUID, encode_payload(text), response=response)
    if post_write_delay > 0:
        await asyncio.sleep(post_write_delay)


async def run(args: argparse.Namespace) -> int:
    print(f"Scanning for {args.name!r}...")
    device = await find_device(args.name, args.address, args.scan_timeout)
    if device is None:
        print("Device not found. Check that the M5StampS3 BAT is powered and advertising.", file=sys.stderr)
        return 1

    print(f"Connecting to {device.name or 'BLE device'} ({device.address})...")
    async with BleakClient(device) as client:
        if not client.is_connected:
            print("Connection failed.", file=sys.stderr)
            return 1

        if args.once is not None:
            await send_once(client, args.once, not args.without_response, args.post_write_delay)
            print("Sent.")
            return 0

        print("Connected. Type text and press Enter. Ctrl-D or Ctrl-C exits.")
        loop = asyncio.get_running_loop()
        while True:
            try:
                line = await loop.run_in_executor(None, input, "> ")
            except (EOFError, KeyboardInterrupt):
                print()
                return 0

            await send_once(client, line, not args.without_response, args.post_write_delay)
            print("Sent.")


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Send typed text to an M5StampS3 BAT TFT over BLE.")
    parser.add_argument("--name", default=DEFAULT_DEVICE_NAME, help="BLE device name to scan for.")
    parser.add_argument("--address", help="BLE address/identifier. On macOS this is often a UUID.")
    parser.add_argument("--scan-timeout", type=float, default=10.0, help="Scan timeout in seconds.")
    parser.add_argument(
        "--post-write-delay",
        type=float,
        default=DEFAULT_POST_WRITE_DELAY,
        help="Seconds to keep the connection open after each write.",
    )
    parser.add_argument(
        "--without-response",
        action="store_true",
        help="Use BLE write without response. The default is safer write with response.",
    )
    parser.add_argument("--once", help="Send one message and exit.")
    return parser.parse_args()


if __name__ == "__main__":
    raise SystemExit(asyncio.run(run(parse_args())))
