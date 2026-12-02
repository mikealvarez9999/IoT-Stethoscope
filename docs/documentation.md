# ESP32 IoT Stethoscope: Student Replication Guide

This manual documents the exact hardware wiring, firmware setup, and operating steps needed to build and run the **IoT-Based Stethoscope** on a breadboard. Everything here reflects the tested working circuit and real troubleshooting findings from the bench.

*Quick reference sheets: [Wiring & Circuit Sheet](./wiring_and_circuit.md) | [Build Walkthrough](./walkthrough.md)*

---

## 1. System Overview

The device turns a standard mechanical stethoscope into a wireless heartbeat monitor with a browser interface:

1. **Acoustic Pickup (`MAX4466`):** The stethoscope chestpiece channels chest vibrations onto the `MAX4466` microphone module, turning sound pressure into tiny electrical waves.
2. **Amplification (`LM386`):** The `LM386` audio amplifier IC boosts those waves roughly **50 times** (`10uF` + `1k ohm` across Pins 1 and 8) so the microcontroller can read them cleanly.
3. **Filtering & Sampling (`ESP32`):** The `ESP32-DEVKIT-V1` samples `GPIO 34` at `2000 Hz` (12-bit ADC), removes slow voltage drift, applies a **`25-150 Hz` bandpass filter**, and measures intervals between beats to estimate **BPM**.
4. **Local Wi-Fi Dashboard:** The ESP32 creates a Wi-Fi hotspot (`IoT-Stethoscope`) and serves a live webpage at `http://192.168.4.1` where you can view the waveform, check BPM, and record or download `.wav` clips.

---

## 2. Components Required (Exact Working Build)

### Active Modules & Power
| Component | Qty | Role in the Circuit |
|---|---|---|
| **ESP32-DEVKIT-V1** | 1 | Samples audio on `GPIO 34`, runs DSP filtering, and hosts the Wi-Fi dashboard. |
| **MAX4466 Electret Mic Module** | 1 | Captures chest sounds and pre-amplifies them (25x-125x adjustable via back screw). |
| **LM386 Audio Amplifier IC** | 1 | Second-stage amplifier boosting signal ~50x before the ESP32 ADC. |
| **2S 18650 Battery Holder + 2x Cells** | 1 | Portable `7.4V-8.4V` DC battery supply. |
| **5V DC-DC Buck Converter** | 1 | Steps battery voltage down to a regulated `5.0V` rail. |
| **Physical Stethoscope** | 1 | Metal chestpiece + shortened tube coupled to the microphone. |
| **Breadboard & Jumper Wires** | 1 set | Solderless interconnection (M-M, M-F, F-F wires). |

### Capacitors
| Value | Qty | Placement & Purpose |
|---|---|---|
| **`0.1uF` ceramic** | 2 | **`C1`:** AC-couples `MAX4466 OUT` into the input divider. **`C_lpf`:** Shunts high-frequency hiss to `GND` at `GPIO 34`. |
| **`47nF` (`0.047uF`) ceramic** | 1 | **`C5`:** In series with `10 ohm` on LM386 Pin 5 (Zobel stability network to stop oscillation). |
| **`10uF 25V` electrolytic** | 2 | **`C2`:** In series with `1k` across LM386 Pins 1 & 8 (~50x gain). **`C3`:** Pin 7 (`BYPASS`) to `GND` for amplifier stability. |
| **`100uF 50V` electrolytic** | 1 | **`C4`:** Blocks the `~2.5V` DC offset at LM386 Pin 5 before the ADC filter stage. |

### Resistors
| Value | Qty | Placement & Purpose |
|---|---|---|
| **`10k ohm`** | 4 | **`R_div1` & `R_div2` (2 pcs):** 50% input divider before LM386 Pin 3 (replaces the loose 3-pin trimpot). **`R_bias1` & `R_bias2` (2 pcs):** Centers the signal at `1.65V` on `GPIO 34`. |
| **`1k ohm`** | 2 | **`R_gain`:** In series with `C2 (10uF)` between LM386 Pins 1 & 8. **`R_lpf`:** Forms an RC low-pass filter (`fc ~ 1.59 kHz`) with `C_lpf` into `GPIO 34`. |
| **`10 ohm`** | 1 | **`R3`:** In series with `C5 (47nF)` to `GND` on LM386 Pin 5. |

### Spare Kit Parts Left Unused (Do Not Wire)
- **3-Pin Trimpot:** Excluded because its short pins did not grip reliably inside the breadboard sockets (which caused a dead flat line). The two `10k ohm` resistors (`R_div1`, `R_div2`) replace it permanently.
- **UA741CP & BC547:** Not needed since `MAX4466` + `LM386` handle amplification cleanly (and `UA741CP` performs poorly on a single `5V` supply).
- **`15k ohm` & `2k ohm` Resistors:** Kept as spares (optional stronger divider if clipping ever occurs).

---

## 3. Circuit Diagram & Design Corrections

```text
[2S 18650 Battery (7.4V - 8.4V)]
        |
        v
[5V Buck Converter] --(+5V)--> ESP32 VIN  (DISCONNECT BEFORE PLUGGING USB!)
        |
        +-------------(+5V)--> LM386 Pin 6 (Vs)

[ESP32 3V3 Pin] ------(+3.3V)--> MAX4466 VCC
                                 MAX4466 GND --> Common GND
                                 MAX4466 OUT --> C1 (0.1uF) --> R_div1 (10k) --+--> LM386 Pin 3 (+IN)
                                                                               |
                                                                R_div2 (10k) --+--> Common GND

LM386 Pin 1 & 8 : C2 (10uF, + on Pin 1) + R_gain (1k ohm) in series      [~50x Gain]
LM386 Pin 2 (-IN): Common GND
LM386 Pin 4 (GND): Common GND
LM386 Pin 7 (BYP): C3 (10uF, + on Pin 7) --> Common GND
LM386 Pin 5 (OUT): +--> C5 (47nF) --> R3 (10 ohm) --> Common GND         [Zobel]
                   +--> C4 (100uF, + on Pin 5) --> R_lpf (1k ohm) --> ESP32 GPIO 34
                                                                           |
                                                 C_lpf (0.1uF) --> GND ----+
                                                 R_bias1 (10k) --> 3.3V ---+  [1.65V Bias]
                                                 R_bias2 (10k) --> GND ----+
```

### Three Critical Changes from the Faculty Sample Sheet
1. **No `10k` pull-up resistor (`R1`) on the mic:** The sample schematic was drawn for a bare 2-pin electret capsule. The `MAX4466` board already biases its capsule internally, so adding `R1` on `OUT` breaks the output stage.
2. **Added `1.65V` bias divider (`R_bias1` + `R_bias2`) at `GPIO 34`:** `C4 (100uF)` blocks DC, making the signal swing negative and positive around `0V`. Because the ESP32 ADC only reads `0V` to `3.3V`, feeding `C4` directly into `GPIO 34` clips the negative half of every heartbeat. Two `10k` resistors between `3.3V` and `GND` lift the baseline to `1.65V` (`ADC ~2048`).
3. **Series `1k` resistor with `C2` (`~50x` gain instead of `200x`):** Placing `C2 (10uF)` alone across LM386 Pins 1 and 8 forces `200x` gain, which clips when driven by the `MAX4466`. Adding `1k ohm` in series sets a clean `~50x` gain.

---

## 4. Pin-by-Pin Breadboard Wiring Tables

### Power Rails
| Source | Destination | Check / Rule |
|---|---|---|
| 2S Battery `+` / `-` | Buck Converter `IN+` / `IN-` | `7.4V` to `8.4V` input |
| Buck Converter `OUT+` / `OUT-` | Breadboard `+5V` / `GND` rails | Verify `5.0V` with a multimeter first |
| Breadboard `+5V` / `GND` rails | ESP32 `VIN` / `GND` | Unplug `+5V` from `VIN` before connecting USB |
| ESP32 `3V3` pin | Breadboard `+3.3V` rail | Keep `+3.3V` separate from `+5V` |

### Stage 1: MAX4466 & Fixed Input Divider
| Pin / Leg | Connects To | Purpose |
|---|---|---|
| MAX4466 `VCC` | `+3.3V` rail | Lower noise than the `5V` buck rail |
| MAX4466 `GND` | `GND` rail | Common ground |
| MAX4466 `OUT` | `C1 (0.1uF)` leg 1 | Raw pre-amplified audio |
| `C1 (0.1uF)` leg 2 | `R_div1 (10k)` leg 1 | Blocks DC from MAX4466 |
| `R_div1 (10k)` leg 2 | LM386 **Pin 3 (`+INPUT`)** | Delivers 50% signal amplitude |
| `R_div2 (10k)` | LM386 **Pin 3** to **`GND` rail** | Completes divider and references Pin 3 |

### Stage 2: LM386 Chip (Top View, Notch Facing Up)
```text
       +--u--+
Pin 1  |1   8|  Pin 8   (10uF + on Pin 1 -> 1k ohm -> Pin 8)
Pin 2  |2   7|  Pin 7   (10uF + on Pin 7, - to GND)
Pin 3  |3   6|  Pin 6   (+5V rail)
Pin 4  |4   5|  Pin 5   (Zobel + 100uF + leg)
       +-----+
```

| LM386 Pin | Label | Connects To |
|---|---|---|
| **Pin 1** | `GAIN` | `C2 (10uF)` **positive (`+`)** leg |
| **Pin 2** | `-INPUT` | `GND` rail |
| **Pin 3** | `+INPUT` | Junction of `R_div1 (10k)` and `R_div2 (10k)` |
| **Pin 4** | `GND` | `GND` rail |
| **Pin 5** | `VOUT` | `C5 (47nF)` AND `C4 (100uF)` **positive (`+`)** leg |
| **Pin 6** | `Vs` | `+5V` rail |
| **Pin 7** | `BYPASS` | `C3 (10uF)` **positive (`+`)** leg (`C3 -` leg to `GND`) |
| **Pin 8** | `GAIN` | `1k ohm` resistor -> `C2 (10uF)` **negative (`-`)** leg |

*Zobel stability branch on Pin 5:* `C5 (47nF)` from Pin 5 to an empty row, then `R3 (10 ohm)` from that row to `GND`.

### Stage 3: Low-Pass Filter & `1.65V` Centering Divider
| Component | Leg 1 | Leg 2 | Purpose |
|---|---|---|---|
| `C4 (100uF)` | LM386 **Pin 5 (`+`)** | Empty row (`-`) | Removes LM386 DC offset |
| `R_lpf (1k)` | Same row as `C4 (-)` | ESP32 **`GPIO 34`** (`D34`) | RC filter resistor |
| `C_lpf (0.1uF)` | ESP32 **`GPIO 34`** | **`GND` rail** | Cuts hiss above `~1.59 kHz` |
| `R_bias1 (10k)` | **`+3.3V` rail** | ESP32 **`GPIO 34`** | Pulls resting voltage up toward `1.65V` |
| `R_bias2 (10k)` | **`GND` rail** | ESP32 **`GPIO 34`** | Pulls resting voltage down toward `1.65V` |

---

## 5. Step-by-Step Build & Flashing Procedure

1. **Check the Buck Converter Output:** Power the buck converter from the 2S battery holder alone and measure `OUT+` with a multimeter to confirm `5.0V` before inserting the ESP32 or LM386.
2. **Wire the Breadboard:** Insert the LM386 notch-up across the center channel and wire Stages 1 to 3. Verify electrolytic capacitor polarity (the striped side with the shorter leg is `-`).
3. **Couple the Stethoscope:** Shorten the rubber tubing near the chestpiece, position the chestpiece stem/opening directly over the MAX4466 black felt face (leaving a tiny air pocket so tape does not flatten the felt), and tape around the perimeter. If your stethoscope has a dual-sided head, rotate the stem so the **flat diaphragm side** is open.
4. **Flash the Firmware:**
   - **Disconnect the `+5V` buck wire from ESP32 `VIN`** before plugging in USB.
   - Open `firmware/stethoscope_iot/stethoscope_iot.ino` in Arduino IDE (board: `ESP32 Dev Module`) and click **Upload**, or run:
     ```bash
     arduino-cli compile --upload -p /dev/ttyUSB0 --fqbn esp32:esp32:esp32 firmware/stethoscope_iot/stethoscope_iot.ino
     ```
   - Unplug USB and reconnect the buck `+5V` wire to `VIN` for battery operation. *(If testing over USB without batteries, bridge ESP32 `VIN` to the breadboard `+5V` rail so LM386 Pin 6 still receives `5V`.)*
5. **Firmware DSP Summary (`stethoscope_iot.ino`):**
   - Samples `GPIO 34` at `2000 Hz`.
   - Subtracts slow DC drift continuously (`dcEstimate`).
   - Runs a `25 Hz` Butterworth high-pass filter + `150 Hz` Butterworth low-pass filter in Heart Mode.
   - Detects beats on rising edges (`fastEnv > 1.55 * slowEnv`) with a `400 ms` refractory period (`150 BPM` max) to avoid double-counting S1/S2.

---

## 6. Known Bench Limitation: Microphone Noise & Reading Inaccuracies

In our physical build, **the stethoscope rubber tubing was too narrow to insert the MAX4466 microphone capsule inside**, so the chestpiece was **taped directly onto the microphone** using standard tape instead of heat-shrinking or melting the joint airtight.

- **What goes wrong with tape:** Regular tape leaves microscopic air leaks and flexes slightly whenever fingers hold the chestpiece. Ambient room sounds, skin friction, and tiny hand tremors leak in as continuous low-frequency noise.
- **Impact on readings:** Before adding the `25 Hz` high-pass filter and rising-edge detector, continuous rumble locked the BPM display at `186 BPM`. Even after the firmware fixes (which recover clean audible "lub-dub" recordings when held still), shifting the chestpiece or squeezing the taped area injects noise that makes BPM fluctuate or misread.
- **Mitigation on the bench:** Hold the chestpiece lightly by its metal rim (not by the tape or wires), press flat against bare skin in a quiet room, and hold still/breathe shallowly for 5-10 seconds while capturing.
- **Permanent fix for cleaner readings:** Replace tape with **heat-shrink tubing**, a stepped rubber coupler, or a rigid ring of **hot-melt glue / silicone sealant** so the air cavity between the chestpiece and mic is airtight and motionless.

---

## 7. Running the Stethoscope & Recording `.wav` Clips

1. **Power On:** Insert charged 18650 batteries into the 2S holder (or run via USB with LM386 Pin 6 powered).
2. **Connect to Wi-Fi:** Join network **`IoT-Stethoscope`** (password: **`stethoscope`**) from a phone or laptop. Keep the connection if prompted about no internet access.
3. **Open the Dashboard:** Browse to **`http://192.168.4.1`** and confirm the top-right status badge turns green (`Live`).
4. **Verify Baseline:** Lightly tap the diaphragm; you should see clear spikes on the plot and **`Signal Level (RMS)`** jump upward.
5. **Take a Chest Reading:**
   - Keep the dropdown on **`Heart Mode (150 Hz LPF)`** (runs the `25-150 Hz` bandpass filter).
   - Place the flat diaphragm lightly left of the sternum (just below the left nipple) and stay still for 5-10 seconds.
   - Use **Display Gain** to scale waveform height if needed.
6. **Record & Play Audio:** Click **Record Audio**, wait 10-15 seconds, click **Stop Recording**, then play directly in the browser or click **Download WAV**.
