# IoT-Based Stethoscope: Complete Project Documentation

Welcome to the full documentation for the **IoT-Based Stethoscope** project. This guide explains everything from the very basics, using plain, everyday language so anyone can understand how the project works, how it was built, how to use it, and what real-world limitations we ran into along the way.

*Looking for quick reference sheets? Check out the [Wiring & Circuit Guide](./wiring_and_circuit.md) or the [Build Walkthrough](./walkthrough.md).*

---

## 1. Introduction

A traditional doctor's stethoscope is simple and reliable, but it has clear limits:
- Only **one person** can listen at a time through the ear tubes.
- You **cannot see** the heartbeat wave on a screen.
- You **cannot record, save, or send** the heartbeat sound to another doctor or computer for later review.

This project solves those problems by turning an ordinary mechanical stethoscope into a **smart, wireless IoT (Internet of Things) Stethoscope**. Using an affordable **ESP32 microcontroller** (a tiny computer with built-in Wi-Fi), a sensitive **microphone module**, and a small **audio amplifier**, it captures the faint "lub-dub" sound from your chest, cleans up background noise, counts your **Beats Per Minute (BPM)**, and creates its own private Wi-Fi website. Any phone or laptop can open that webpage to **watch the live heartbeat wave, check the heart rate, and record or play back `.wav` audio clips**, with no internet connection or extra mobile app required.

---

## 2. What Is This Device and How Does It Work?

Think of the system as a 4-step pipeline from your chest to your screen:

1. **Pick Up the Sound (Stethoscope + Microphone):**
   The metal stethoscope chestpiece gathers tiny vibrations from your heartbeat and sends them onto a **MAX4466 microphone board**. The microphone turns those physical sound waves into tiny electrical ripples.
2. **Boost the Signal (Amplifier Chip):**
   Heartbeat electrical ripples are extremely weak. An **LM386 audio amplifier chip** boosts those ripples roughly **50 times louder** so the microcontroller can read every detail clearly.
3. **Clean & Measure (ESP32 Brain):**
   The **ESP32-DEVKIT-V1** measures that electrical wave **2,000 times every second**. Its software removes steady voltage drift, blocks out low shaky rumble (below `25 Hz`) and high-pitched hiss (above `150 Hz`), and counts the spacing between beats to calculate your **BPM**.
4. **Show It Wirelessly (Built-in Webpage):**
   The ESP32 broadcasts a Wi-Fi hotspot named **`IoT-Stethoscope`**. When you connect with your phone or laptop and open `http://192.168.4.1`, a live medical-style monitor appears right in your browser.

---

## 3. Components Actually Used (Plain-English Breakdown)

Below are the exact components used in the final working breadboard circuit, along with why each part is there:

### Active Electronics & Power
| Component | Qty Used | Plain-English Purpose |
|---|---|---|
| **ESP32-DEVKIT-V1** | 1 pc | The brain of the project. Reads the sound wave on pin `GPIO 34`, filters out noise, calculates BPM, and hosts the Wi-Fi webpage. |
| **MAX4466 Electret Microphone Module** | 1 pc | A tiny microphone pre-mounted on a purple board with a built-in pre-amplifier and a small adjustment screw on the back. |
| **LM386 Audio Amplifier IC** | 1 pc | An 8-pin audio chip that boosts the microphone signal roughly **50 times** stronger so heartbeats are loud and clear. |
| **2S 18650 Battery Holder (+ 2x 3.7V cells)** | 1 pc | Holds two rechargeable lithium batteries in series (about `7.4V` to `8.4V`), letting you use the stethoscope wirelessly without a USB cable. |
| **5V DC-DC Buck Converter** | 1 pc | Safely steps down the `~7.4V-8.4V` battery power to a steady `5.0V` so it will not burn out the ESP32 or LM386. |
| **Physical Stethoscope** | 1 pc | Collects and concentrates chest sounds onto the microphone. |
| **Breadboard & Jumper Wires** | 1 set | Connects all parts without soldering so everything can be tested and adjusted easily. |

### Capacitors (Small Charge Tanks That Block DC or Smooth Noise)
| Capacitor | Qty Used | What It Does in Simple Terms |
|---|---|---|
| **`0.1uF` Ceramic (`C1`, `C_lpf`)** | 2 pcs | **#1 (`C1`):** Lets AC sound waves pass from the mic while blocking steady voltage. **#2 (`C_lpf`):** Drains high-pitched hiss to ground before the ESP32 reads the signal. |
| **`47nF` Ceramic (`C5`)** | 1 pc | Works with the `10 ohm` resistor on LM386 Pin 5 to stop the amplifier from buzzing or whistling at very high frequencies. |
| **`10uF 25V` Electrolytic (`C2`, `C3`)** | 2 pcs | **#1 (`C2`):** Works with a `1k` resistor across Pins 1 and 8 to set LM386 gain to ~50x. **#2 (`C3`):** Stabilizes Pin 7 (`BYPASS`) so the amplifier stays calm and noise-free. |
| **`100uF 50V` Electrolytic (`C4`)** | 1 pc | Blocks the steady `2.5V` resting voltage coming out of the LM386 chip, passing only the pure up-and-down heartbeat wave toward the ESP32. |

### Resistors (Small Parts That Control Signal Size & Voltage)
| Resistor | Qty Used | What It Does in Simple Terms |
|---|---|---|
| **`10k ohm`** | 4 pcs | **2 pcs (`R_div1`, `R_div2`):** Cut the mic volume in half before the LM386 (replacing the loose 3-pin trimpot). **2 pcs (`R_bias1`, `R_bias2`):** Center the signal at `1.65V` (`3.3V / 2`) so the ESP32 can read both the top and bottom halves of every heartbeat. |
| **`1k ohm`** | 2 pcs | **#1 (`R_gain`):** Connects in series with `C2 (10uF)` between LM386 Pins 1 & 8 to set medium-high ~50x gain without clipping. **#2 (`R_lpf`):** Pairs with `C_lpf (0.1uF)` to soften high-frequency hiss. |
| **`10 ohm`** | 1 pc | Connects in series with `47nF` (`C5`) to ground on LM386 Pin 5 for amplifier stability (Zobel network). |

### Parts from the Original Kit That Were NOT Used (and Why)
- **3-Pin Trimpot (Variable Resistor):** Left out because its short pins did not grip reliably inside the breadboard sockets, which caused the signal to drop to a flat line. Replacing it with two **`10k ohm` resistors** gave a rock-solid connection, while the small screw on the back of the MAX4466 still lets you adjust sensitivity if needed.
- **UA741CP Op-Amp & BC547 Transistor:** Not needed because the MAX4466 board and LM386 IC already handle both amplification stages cleanly (and the older UA741CP chip does not perform well on a single `5V` supply).
- **`15k ohm` and `2k ohm` Resistors:** Kept as spares (can replace the `10k/10k` divider if you ever want to reduce signal volume further).

---

## 4. Circuit Diagram & How the Signal Flows

```
[2S 18650 Battery (7.4V - 8.4V)]
        |
        v
[5V Buck Converter] --(+5V)--> ESP32 VIN  (UNPLUG THIS WIRE WHEN USING USB!)
        |
        +-------------(+5V)--> LM386 Pin 6 (Vs)

[ESP32 3V3 Pin] ------(+3.3V)--> MAX4466 VCC
                                 MAX4466 GND --> Common GND
                                 MAX4466 OUT --> C1 (0.1uF) --> R_div1 (10k) --+--> LM386 Pin 3 (+IN)
                                                                               |
                                                                R_div2 (10k) --+--> Common GND

LM386 Pin 1 & 8 : C2 (10uF, + on Pin 1) in series with R_gain (1k ohm)  [~50x Gain]
LM386 Pin 2 (-IN): Common GND
LM386 Pin 4 (GND): Common GND
LM386 Pin 7 (BYP): C3 (10uF, + on Pin 7) --> Common GND
LM386 Pin 5 (OUT): +--> C5 (47nF) --> R3 (10 ohm) --> Common GND       [Stability]
                   +--> C4 (100uF, + on Pin 5) --> R_lpf (1k ohm) --> ESP32 GPIO 34
                                                                           |
                                                 C_lpf (0.1uF) --> GND ----+
                                                 R_bias1 (10k) --> 3.3V ---+  [Centers signal
                                                 R_bias2 (10k) --> GND ----+   at 1.65V]
```

### Two Important Fixes Over the Faculty Reference Schematic
If you compare this circuit with the sample instruction document, you will notice two major fixes that make it actually work with an ESP32 and a MAX4466 board:
1. **Removed the `10k` pull-up resistor (`R1`) on the mic:** The classroom diagram was drawn for a bare 2-pin microphone capsule that needs external power through a resistor. Our purple **MAX4466 board** already has that circuit built inside, so adding `R1` to `OUT` would distort its output.
2. **Added two `10k` centering resistors (`R_bias1` & `R_bias2`) on `GPIO 34`:** After capacitor `C4` blocks the steady `2.5V` offset, the sound wave swings positive and negative around `0V`. However, the ESP32 input pin (`GPIO 34`) can **only read positive voltages between `0V` and `3.3V`**. Without those two `10k` resistors lifting the resting voltage to `1.65V` (halfway between `0V` and `3.3V`), the entire bottom half of every heartbeat wave gets chopped off.
3. **Used `1k + 10uF` instead of `10uF` alone on LM386 Pins 1 & 8:** Putting `10uF` alone sets LM386 gain to **200x**, which overloads and clips when fed by the pre-amplified MAX4466. Removing `C2` completely gives **20x** (very clean, slightly quiet), while adding a **`1k ohm` resistor in series with `C2`** gives a sweet-spot **~50x medium-high gain**.

---

## 5. Complete Pinout & Wiring Tables

### Power Rails
| From | To | Important Note |
|---|---|---|
| 2S Battery Holder `+` (Red) | Buck Converter `IN+` | `7.4V` to `8.4V` input |
| 2S Battery Holder `-` (Black) | Buck Converter `IN-` | |
| Buck Converter `OUT+` | Breadboard `+5V` rail | Check with a multimeter that it reads `5.0V` first |
| Buck Converter `OUT-` | Breadboard `GND` rail | Everything shares this common ground |
| Breadboard `+5V` rail | ESP32 `VIN` | **Unplug when connected to PC via USB!** |
| Breadboard `GND` rail | ESP32 `GND` | |
| ESP32 `3V3` pin | Breadboard `+3.3V` rail | Keep `+3.3V` and `+5V` on separate breadboard strips |

### Stage 1: MAX4466 Mic & Fixed Volume Divider
| Component / Pin | Connects To | Purpose |
|---|---|---|
| MAX4466 `VCC` | `+3.3V` rail | Cleaner analog power than the 5V buck rail |
| MAX4466 `GND` | `GND` rail | Ground return |
| MAX4466 `OUT` | `C1` (`0.1uF`) leg 1 | Outputs audio signal |
| `C1` (`0.1uF`) leg 2 | `R_div1` (`10k`) leg 1 | Blocks DC offset from mic |
| `R_div1` (`10k`) leg 2 | LM386 **Pin 3** | Sends half-strength signal to amplifier |
| `R_div2` (`10k`) | LM386 **Pin 3** to **`GND`** | Completes divider and prevents Pin 3 from floating |

### Stage 2: LM386 Chip Pinout (8-Pin IC)
*Place the chip across the center gap of the breadboard with the small U-shaped notch facing UP. Pin 1 is top-left, counting down 1-2-3-4 on the left and back up 5-6-7-8 on the right.*

```
       +--u--+
Pin 1  |1   8|  Pin 8   (GAIN: C2 10uF + on Pin 1 -> 1k resistor -> Pin 8)
Pin 2  |2   7|  Pin 7   (BYPASS: C3 10uF + on Pin 7, - to GND)
Pin 3  |3   6|  Pin 6   (Vs: +5V rail)
Pin 4  |4   5|  Pin 5   (VOUT: Zobel + C4 100uF +)
       +-----+
```

| LM386 Pin | Label | Connects To |
|---|---|---|
| **Pin 1** | `GAIN` | `C2` (`10uF`) **positive (`+`)** leg |
| **Pin 2** | `-INPUT` | `GND` rail |
| **Pin 3** | `+INPUT` | Junction where `R_div1` (`10k`) and `R_div2` (`10k`) meet |
| **Pin 4** | `GND` | `GND` rail |
| **Pin 5** | `VOUT` | Connects to **both** `C5` (`47nF`) and `C4` (`100uF`) **positive (`+`)** leg |
| **Pin 6** | `Vs` | `+5V` rail |
| **Pin 7** | `BYPASS` | `C3` (`10uF`) **positive (`+`)** leg (`C3 -` leg goes to `GND`) |
| **Pin 8** | `GAIN` | `1k ohm` resistor -> `C2` (`10uF`) **negative (`-`)** leg |

*Zobel Stability Network on Pin 5:* Connect `C5` (`47nF`) from Pin 5 to a spare row, then connect `R3` (`10 ohm`) from that row to `GND`.

### Stage 3: Noise Filter & `1.65V` Centering Divider (Into ESP32)
| Component | Leg 1 | Leg 2 | Purpose |
|---|---|---|---|
| `C4` (`100uF`) | LM386 **Pin 5** (`+` leg) | Empty breadboard row (`-` leg) | Removes steady DC voltage |
| `R_lpf` (`1k`) | Same row as `C4 (-)` | ESP32 **`GPIO 34`** (`D34`) | Forms high-frequency filter with `C_lpf` |
| `C_lpf` (`0.1uF`) | ESP32 **`GPIO 34`** | **`GND` rail** | Reduces hiss above ~1.6 kHz |
| `R_bias1` (`10k`) | **`+3.3V` rail** | ESP32 **`GPIO 34`** | Pulls resting voltage up toward `1.65V` |
| `R_bias2` (`10k`) | **`GND` rail** | ESP32 **`GPIO 34`** | Pulls resting voltage down toward `1.65V` |

---

## 6. Setup Methodology (Step-by-Step Build)

### Step 1: Verify Power First
Never plug chips into an untested power supply. Connect the 2S battery holder to the buck converter and check with a multimeter that `OUT+` reads **`5.0V`**. Disconnect the battery before wiring the breadboard.

### Step 2: Assemble the Breadboard
Follow the tables in Section 5 from Stage 1 to Stage 3:
- Double-check **electrolytic capacitor polarity**: the side with the white/grey stripe and shorter leg is **negative (`-`)**; the longer leg is **positive (`+`)**.
- Double-check the **LM386 notch orientation** so Pin 1 and Pin 6 are not swapped.
- Keep `+5V` and `+3.3V` on completely separate side power rails.

### Step 3: Attach the Physical Stethoscope
- Remove the earpieces/tubing or shorten the rubber tube near the chestpiece.
- In our build, because the stethoscope's rubber tube was too narrow to push the MAX4466 microphone capsule inside, we placed the chestpiece directly over the microphone's black felt face (leaving a tiny air cavity so the tape does not press flat onto the felt) and taped it shut around the edges. *(See Section 7 below for the exact noise trade-offs of taping vs. heat-sealing.)*
- Make sure if your stethoscope has a two-sided chestpiece (flat diaphragm on one side, small cup bell on the other), the metal stem is rotated so the **flat diaphragm side is open**.

### Step 4: Flash the ESP32 Firmware
1. **Disconnect the `+5V` buck converter wire from ESP32 `VIN`** before plugging in USB.
2. Connect the ESP32-DEVKIT-V1 to your computer via a Micro-USB data cable.
3. Open `firmware/stethoscope_iot/stethoscope_iot.ino` in **Arduino IDE** (select board **ESP32 Dev Module** and your COM/`/dev/ttyUSB0` port) and click **Upload**, or run via CLI:
   ```bash
   arduino-cli compile --upload -p /dev/ttyUSB0 --fqbn esp32:esp32:esp32 firmware/stethoscope_iot/stethoscope_iot.ino
   ```
4. Once uploaded, you can unplug USB and reconnect the `+5V` buck converter wire to `VIN` for wireless battery operation. *(Tip: if testing over USB without the battery, temporarily bridge ESP32 `VIN` to the `+5V` rail so LM386 Pin 6 still gets 5V power.)*

### Step 5: How the Firmware Cleans the Sound & Counts BPM
Inside `stethoscope_iot.ino`, the ESP32 does three smart jobs in real time:
- **Auto-Centering:** Even if resistors vary slightly (e.g., `1.60V` instead of `1.65V`), a slow moving average continuously tracks and subtracts the resting voltage so the waveform always centers at `0`.
- **Bandpass Noise Filtering (Heart Mode: `25 Hz` to `150 Hz`):** Real heartbeats ("lub-dub") live mostly between `30 Hz` and `150 Hz`. The firmware runs a **25 Hz high-pass filter** to block slow hand-shake/breathing rumble and a **150 Hz low-pass filter** to block voice chatter and electrical buzz.
- **Rising-Edge Beat Counter (BPM):** Instead of triggering on any constant noise, the firmware compares a fast envelope (`fastEnv`) against the background noise level (`slowEnv`). It only counts a heartbeat when a sudden peak rises at least **55% above the background noise** (`fastEnv > 1.55 * slowEnv`) and waits **`400 ms`** before looking for the next beat so the "dub" (S2) sound is not double-counted as a second heartbeat.

---

## 7. Known Limitation: Microphone Noise, Taped Seal & Reading Inaccuracies

Building real hardware always teaches lessons that do not show up on paper. This is the single biggest real-world issue we observed in this build:

### Why There Is Extra Noise and Occasional BPM Drift
In an ideal mechanical build, you heat-shrink or melt/seal the microphone tightly inside a matching rubber stethoscope tube so **zero outside air** can enter and **zero vibration** happens between the chestpiece and mic.

In our actual build:
- **The stethoscope rubber tube was too narrow** for the MAX4466 microphone capsule to fit inside.
- Instead of heat-melting or molding a custom airtight adapter, the chestpiece was **taped directly onto the microphone using regular tape**.
- **What this causes:**
  1. **Microscopic Air Leaks:** Regular tape does not create a 100% airtight acoustic seal. Outside room sounds, air movement, and clothing rustle sneak into the gap around the microphone.
  2. **Micro-Movement & Tape Flexing:** Because tape flexes slightly whenever your fingers hold or press the chestpiece against your skin, tiny hand tremors, skin friction, and tape creaking create continuous **low-frequency rumble**.
  3. **Reading Inaccuracies:** Early in testing (before adding the `25 Hz` high-pass filter and improving the beat detector), that continuous rumble tricked the BPM counter into locking at **`186 BPM`**. Even with the improved `25-150 Hz` filter and rising-edge detector, heavy hand movement or tapping/shifting the tape still lowers the signal-to-noise ratio and can cause the live **BPM** number to fluctuate or misread when the subject moves.

### How to Get Clean Readings Right Now (With Tape)
- Sit quietly and hold your breath for **5 to 10 seconds** while recording.
- Hold the chestpiece gently by its rim (do not squeeze or wiggle the taped joint or the mic wires).
- Apply steady, light-to-moderate pressure flat against bare skin (clothes add loud cloth-rubbing static).

### How to Fix It Permanently (Next Hardware Revision)
- Replace the tape with **thick heat-shrink tubing** heated snugly around a short stepped adapter tube, or seal the perimeter cleanly with **hot-melt glue / silicone sealant** once aligned so the air chamber between the chestpiece and the MAX4466 capsule is completely rigid and airtight.

---

## 8. How to Use the IoT Stethoscope

1. **Power On:** Insert charged 18650 batteries into the 2S holder (or power via USB with `+5V` bridged cleanly). The ESP32 powers up in 2 seconds.
2. **Connect to Wi-Fi:** On your phone or laptop, open Wi-Fi settings and connect to:
   - **Network (SSID):** `IoT-Stethoscope`
   - **Password:** `stethoscope`
   *(Your device may warn "No Internet Connection" - that is normal! Choose "Keep Wi-Fi Connection".)*
3. **Open the Monitor Webpage:** Open any web browser (Chrome, Safari, Firefox) and go to:
   **`http://192.168.4.1`**
4. **Check Signal Health:**
   - Look for the green **`Live`** badge in the top-right corner.
   - Gently tap the stethoscope diaphragm; you should see clear spikes on the blue waveform and the **Signal Level (RMS)** number jump upward.
5. **Measure Heartbeat:**
   - Make sure the filter dropdown is set to **`Heart Mode (150 Hz LPF)`** (default, which runs the 25-150 Hz bandpass filter).
   - Place the flat chestpiece lightly on the left side of your chest (just below the left nipple / left of the breastbone) and stay still for 5-10 seconds.
   - Adjust the **Display Gain** slider if you want the wave taller or shorter on screen.
   - Watch the **BPM** card settle on your resting heart rate.
6. **Record & Listen:**
   - Click **`Record Audio`** (turns red while recording).
   - Click **`Stop Recording`** after 10-15 seconds.
   - An audio player appears right below the buttons: press **Play** to listen to your recorded heartbeat through your phone/laptop speakers or headphones, or click **`Download WAV`** to save the `.wav` audio file!

---

## 9. Conclusion & Future Improvements

This project demonstrates that you can transform an ordinary acoustic stethoscope into a functional **wireless IoT Phonocardiogram (PCG) and Heart Rate monitor** using off-the-shelf analog components and an ESP32. Verified chest `.wav` recordings clearly capture real **"lub-dub" (S1/S2)** heart sounds without amplifier clipping, and the self-hosted browser dashboard makes visualization and audio saving effortless on any device.

### Practical Next Steps to Make It Even Better
- **Airtight Acoustic Coupler:** Heat-seal or 3D-print a rigid acoustic coupler between the chestpiece stem and MAX4466 to eliminate tape flex and ambient room leaks.
- **Soldered Perfboard / PCB:** Moving off the breadboard onto a soldered board will eliminate loose jumper-wire crackling and reduce electrical noise.
- **Cloud Sync / Telemedicine Mode:** Configure `STA_SSID` and `STA_PASS` in `stethoscope_iot.ino` to connect the ESP32 to a clinic/home Wi-Fi router so doctors can inspect the stream across a local network or forward recordings to a cloud server.
