# IoT-Based Stethoscope

A wireless digital stethoscope built with an **ESP32-DEVKIT-V1**, **MAX4466 electret microphone module**, **LM386 audio amplifier (~50x gain)**, and a physical stethoscope chestpiece. The ESP32 samples heart sounds at `2000 Hz`, applies a `25-150 Hz` digital bandpass filter, estimates heart rate (BPM), and hosts a live browser dashboard (`http://192.168.4.1`) over its built-in Wi-Fi hotspot (`IoT-Stethoscope`) with real-time waveform plotting and `.wav` recording/playback.

---

## Repository Structure

```text
IoT-Stethoscope/
├── firmware/
│   └── stethoscope_iot/
│       └── stethoscope_iot.ino    # ESP32 firmware & self-hosted Wi-Fi web dashboard
├── docs/
│   ├── index.html                 # GitHub Pages full project documentation site
│   ├── documentation.md           # Full beginner-friendly project documentation (Markdown)
│   ├── wiring_and_circuit.md      # Pin-by-pin breadboard wiring & circuit fixes
│   └── walkthrough.md             # Build summary, test verification & quick start
├── tools/
│   └── pcg_monitor.py             # Optional USB Serial-to-WAV capture script
└── .gitignore
```

---

## Documentation & GitHub Pages

- **Web Documentation (GitHub Pages):** [docs/index.html](./docs/index.html) *(enable GitHub Pages in **Settings -> Pages -> Deploy from branch `main`, folder `/docs`**)*
- **Full Documentation (Markdown):** [docs/documentation.md](./docs/documentation.md)
- **Breadboard Wiring Guide:** [docs/wiring_and_circuit.md](./docs/wiring_and_circuit.md)
- **Build Walkthrough:** [docs/walkthrough.md](./docs/walkthrough.md)

---

## Quick Start

1. Assemble the hardware following [docs/wiring_and_circuit.md](./docs/wiring_and_circuit.md).
2. Unplug the `5V` buck converter wire from ESP32 `VIN` before connecting USB, then flash [firmware/stethoscope_iot/stethoscope_iot.ino](./firmware/stethoscope_iot/stethoscope_iot.ino):
   ```bash
   arduino-cli compile --upload -p /dev/ttyUSB0 --fqbn esp32:esp32:esp32 firmware/stethoscope_iot/stethoscope_iot.ino
   ```
3. Power the board, connect your phone or laptop to Wi-Fi **`IoT-Stethoscope`** (password: **`stethoscope`**), and open **`http://192.168.4.1`**.
