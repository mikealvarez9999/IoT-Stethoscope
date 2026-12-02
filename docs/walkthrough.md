# IoT-Based Stethoscope Walkthrough

## Summary of Changes

1. **Hardware Wiring & Assembly Guide** ([wiring_and_circuit.md](./wiring_and_circuit.md))
   - Documented the full **MAX4466 -> C1 (10uF) -> 10k/10k Divider -> LM386 (~50x gain) -> 1k/100pF (101) RF Bypass -> 1.65V Bias -> ESP32 `GPIO 34`** circuit using the actual components on the breadboard.
   - Corrected the reference schematic for the hardware used: omitted `R1` (not needed for the MAX4466 breakout module), replaced `C1` (`101` / `100pF`, which blocked audio frequencies) with a **`10uF` electrolytic capacitor** (`+` on `MAX4466 OUT`), and added a `10k + 10k` voltage divider at `GPIO 34` to center the AC-coupled LM386 output at `1.65V` (`ADC ~2048`).
   - Replaced the loose 3-pin trimpot with a fixed `10k + 10k` resistor divider (`R_div1`, `R_div2`) for reliable breadboard contact.
   - Configured the LM386 for medium-high **~50x gain** using `C2 (10uF)` in series with a `1k ohm` resistor between Pins 1 and 8 (avoiding the 200x saturation clipping seen earlier).
   - Added power distribution instructions (2S 18650 + 5V buck converter + USB safety warning).

2. **ESP32 Firmware & Self-Hosted Web Dashboard** ([stethoscope_iot.ino](../firmware/stethoscope_iot/stethoscope_iot.ino))
   - Samples `GPIO 34` at **2000 Hz** (12-bit, `ADC_11db`).
   - Applies real-time DC offset removal and a switchable 2nd-order Butterworth bandpass filter (**Heart Mode: 25-150 Hz**, **Lung/Wide Mode: 25-600 Hz**, or **Raw**). The 25 Hz high-pass filter removes low-frequency hand-tremor and skin-rubbing rumble.
   - Computes live **Heart Rate (BPM)** using a rising-edge envelope detector (`fastEnv > 1.55 * slowEnv`) with a `400 ms` refractory period (avoiding S1/S2 double-counting and false `186 BPM` lock-ons).
   - Hosts a Wi-Fi Access Point (`IoT-Stethoscope`, password `stethoscope`, URL `http://192.168.4.1`) with an embedded HTML5/JS dashboard featuring a live PCG waveform, BPM/RMS readouts, display gain slider, and in-browser `.wav` recording and playback.

3. **Full Project Documentation & GitHub Pages Site** ([documentation.md](./documentation.md) | [index.html](./index.html))
   - Added a student replication manual covering the system overview, exact components used, Cirkit-style circuit diagram, pinout tables, build & flashing procedure, operating guide, and honest notes on the taped chestpiece acoustic seal and microphone noise limitations.

4. **Offline Serial-to-WAV Tool** ([pcg_monitor.py](../tools/pcg_monitor.py))
   - Added a Python CLI utility to log Serial Plotter samples and export `.wav` files during USB breadboard debugging.

---

## Verification & Hardware Testing Results

- **ESP32 Firmware Build & Flash:**
  - Compiled cleanly with `arduino-cli compile --fqbn esp32:esp32:esp32 firmware/stethoscope_iot/stethoscope_iot.ino`.
  - Flashed onto `ESP32-D0WD-V3` (`/dev/ttyUSB0`) with hash verification passing.
- **Audio & Waveform Verification:**
  - Chest recordings captured through the self-hosted `.wav` recorder clearly reproduce audible **"lub-dub" (S1/S2)** heartbeats at a steady resting rhythm without clipping.
  - Because the chestpiece was taped to the MAX4466 (rather than heat-sealed/melted shut inside narrow tubing), slight ambient noise and handling rumble remain present if the chestpiece moves during measurement.

---

## Quick Start on Hardware

1. Assemble the breadboard circuit following [wiring_and_circuit.md](./wiring_and_circuit.md).
2. **Disconnect the 5V buck converter from ESP32 `VIN`**, connect the ESP32 via USB, and flash [stethoscope_iot.ino](../firmware/stethoscope_iot/stethoscope_iot.ino) using Arduino IDE or `arduino-cli`.
3. Power the board (via battery/buck converter on `VIN`, or USB with LM386 `Pin 6` powered from `VIN`).
4. Connect your phone or laptop to the **`IoT-Stethoscope`** Wi-Fi network (password: `stethoscope`) and open **`http://192.168.4.1`**.
5. Hold the chestpiece lightly and steadily on the left side of your chest to view the live PCG wave, BPM, and record `.wav` clips.
