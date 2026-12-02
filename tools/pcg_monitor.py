#!/usr/bin/env python3
"""
Offline PCG Serial Monitor & WAV Recorder for IoT-Based Stethoscope.

Reads integer samples from ESP32 USB Serial (115200 baud) when ENABLE_SERIAL_PLOTTER
is enabled (or using the faculty's basic Serial sketch), prints min/max/avg stats
to verify the 1.65V (~2048) DC bias, and saves a playable 16-bit WAV file.

Usage:
    python3 tools/pcg_monitor.py --port /dev/ttyUSB0 --duration 10 --out heartbeat.wav
"""

import argparse
import sys
import time
import wave
import struct


def record_serial(port: str, baud: int, duration: float, sample_rate: int, out_path: str) -> None:
    try:
        import serial  # type: ignore
    except ImportError:
        print("Error: pyserial is required. Install with: pip install pyserial", file=sys.stderr)
        sys.exit(1)

    samples = []
    print(f"Opening {port} at {baud} baud for {duration}s...")
    with serial.Serial(port, baud, timeout=1) as ser:
        ser.reset_input_buffer()
        start = time.monotonic()
        while (time.monotonic() - start) < duration:
            line = ser.readline().decode("utf-8", errors="ignore").strip()
            if not line:
                continue
            try:
                val = int(line)
                samples.append(val)
            except ValueError:
                continue

    if not samples:
        print("No valid integer samples received. Check port and baud rate.", file=sys.stderr)
        sys.exit(1)

    min_v = min(samples)
    max_v = max(samples)
    avg_v = sum(samples) / len(samples)
    print(f"Captured {len(samples)} samples | min={min_v}, max={max_v}, avg={avg_v:.1f}")

    # Center around 0 and scale to 16-bit PCM
    centered = [max(-32768, min(32767, int((s - avg_v) * 16))) for s in samples]
    with wave.open(out_path, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(sample_rate)
        wf.writeframes(struct.pack(f"<{len(centered)}h", *centered))

    print(f"Saved WAV recording to: {out_path}")


def main() -> None:
    parser = argparse.ArgumentParser(description="ESP32 Stethoscope Serial-to-WAV Logger")
    parser.add_argument("--port", default="/dev/ttyUSB0", help="Serial port (e.g. /dev/ttyUSB0 or COM3)")
    parser.add_argument("--baud", type=int, default=115200, help="Baud rate (default: 115200)")
    parser.add_argument("--duration", type=float, default=10.0, help="Recording duration in seconds")
    parser.add_argument("--rate", type=int, default=500, help="Sample rate in Hz (default: 500 for decimated plotter)")
    parser.add_argument("--out", default="heartbeat.wav", help="Output WAV file path")
    args = parser.parse_args()

    record_serial(args.port, args.baud, args.duration, args.rate, args.out)


if __name__ == "__main__":
    main()
