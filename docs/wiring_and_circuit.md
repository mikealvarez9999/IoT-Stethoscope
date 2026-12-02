# IoT-Based Stethoscope: Hardware Wiring & Assembly Guide

This guide documents the complete hardware assembly using your exact component inventory, with critical electrical fixes applied to your faculty's reference schematic so that it works safely and cleanly with the **ESP32-DEVKIT-V1** and **MAX4466 module**.

---

## 1. Key Corrections Over the Reference Document

1. **MAX4466 Module Replaces Bare Mic + `R1`:**
   - The reference schematic shows a bare 2-pin electret capsule requiring an external pull-up resistor (`R1`).
   - Your **MAX4466 breakout board** already includes the capsule, internal bias resistor, and an adjustable pre-amplifier (25x to 125x). **Do not connect a 10k pull-up resistor to `OUT`.**
2. **1.65V DC Bias Divider at ESP32 `GPIO 34`:**
   - Capacitor `C4` (`100uF`) blocks DC, making the LM386 output swing positive and negative around `0V`.
   - The ESP32 ADC (`GPIO 34`) only measures `0V` to `3.3V`. Feeding negative voltage clips the bottom half of the heartbeat ("lub-dub") and stresses the pin's ESD diodes.
   - Adding two `10k ohm` resistors (`3.3V -> GPIO 34` and `GPIO 34 -> GND`) biases the audio signal at **`1.65V` (ADC ~2048)** so both positive and negative peaks are captured cleanly.
3. **Spare Components Not Used:**
   - `UA741CP` op-amp and `BC547` BJT are left out because the MAX4466 + LM386 already provide two clean amplification stages.

---

## 2. System Block Diagram

```
[2S 18650 Battery (7.4V-8.4V)]
        |
        v
[5V Buck Converter] --(5V)--> ESP32 VIN (disconnect when using USB!)
        |
        +-------------(5V)--> LM386 Pin 6 (Vs)

[ESP32 3.3V] ---------(3.3V)--> MAX4466 VCC (low-noise analog rail)
                                MAX4466 GND --> Common GND
                                MAX4466 OUT --> C1 (0.1uF) --> R_div1 (10k) --+--> LM386 Pin 3 (+IN)
                                                                              |
                                                               R_div2 (10k) --+--> Common GND
[LM386 Pin 2 (-IN)] --> Common GND
[LM386 Pin 4 (GND)] --> Common GND
[LM386 Pin 1 & 8]   --> C2 (10uF, + on Pin 1) + R_gain (1k ohm) in series (~50x gain)
[LM386 Pin 7]       --> C3 (10uF, + on Pin 7) --> Common GND
[LM386 Pin 5 (VOUT)]--> Zobel: C5 (47nF) + R3 (10 ohm) --> Common GND
        |
        +--> C4 (100uF, + on Pin 5) --> R_lpf (1k ohm) --> ESP32 GPIO 34
                                                               |
                                     C_lpf (0.1uF) --> GND ----+
                                     R_bias1 (10k) --> 3.3V ---+
                                     R_bias2 (10k) --> GND ----+
```

---

## 3. Pin-by-Pin Breadboard Wiring Table

### A. Power Distribution
| Source | Destination | Notes |
|---|---|---|
| 2S 18650 Holder (`+`) | Buck Converter `IN+` | 7.4V nominal (8.4V full) |
| 2S 18650 Holder (`-`) | Buck Converter `IN-` | |
| Buck Converter `OUT+` (5V) | Breadboard `+5V` rail | Verify `5.0V` with multimeter first |
| Buck Converter `OUT-` | Breadboard `GND` rail | Common ground for all parts |
| Breadboard `+5V` rail | ESP32 `VIN` | **Unplug when flashing via USB** |
| Breadboard `GND` rail | ESP32 `GND` | |
| ESP32 `3V3` pin | Breadboard `+3.3V` rail | Clean power for MAX4466 & ADC bias |

### B. Stage 1: MAX4466 Microphone & Fixed Resistor Divider
*(Replaces the 3-pin trimpot so there are no loose breadboard pins.)*

| Component / Pin | Connects To | Notes |
|---|---|---|
| MAX4466 `VCC` | `+3.3V` rail | Lower switching noise than 5V |
| MAX4466 `GND` | `GND` rail | |
| MAX4466 `OUT` | `C1` (`0.1uF` ceramic) leg 1 | Blocks DC from MAX4466 |
| `C1` (`0.1uF`) leg 2 | `R_div1` (`10k ohm`) leg 1 | AC-coupled signal into divider |
| `R_div1` (`10k ohm`) leg 2 | LM386 **Pin 3** (`+INPUT`) | 50% attenuation (use `15k` if clipping) |
| `R_div2` (`10k ohm`) | LM386 **Pin 3** (`+INPUT`) to **`GND` rail** | References Pin 3 to GND (use `2k` if clipping) |

### C. Stage 2: LM386 Audio Amplifier
*(Notch at top of IC: Pin 1 is top-left, Pin 4 is bottom-left, Pin 5 is bottom-right, Pin 8 is top-right.)*

| LM386 Pin | Function | Connects To | Notes |
|---|---|---|---|
| Pin 1 | `GAIN` | `C2` (`10uF 25V`) **positive (+)** leg | In series with `1k ohm` to Pin 8 (~50x gain) |
| Pin 8 | `GAIN` | `1k ohm` resistor -> `C2` **negative (-)** leg | Sets medium-high gain without saturating |
| Pin 2 | `-INPUT` | `GND` rail | |
| Pin 3 | `+INPUT` | Junction of `R_div1` and `R_div2` | |
| Pin 4 | `GND` | `GND` rail | |
| Pin 5 | `VOUT` | `C5` (`47nF` ceramic) + `C4` (`100uF 50V`) **positive (+)** leg | Main amplified output |
| Pin 6 | `Vs` | `+5V` rail | Optional: add `10uF` cap from Pin 6 to GND |
| Pin 7 | `BYPASS` | `C3` (`10uF 25V`) **positive (+)** leg | `C3` negative (-) leg to `GND` rail |

**Zobel Network (Prevents High-Frequency Oscillation):**
- `C5` (`47nF` ceramic): one leg to LM386 **Pin 5**, other leg to `R3` (`10 ohm`).
- `R3` (`10 ohm`): one leg to `C5`, other leg to `GND` rail.

> **Tip on Gain (`C2` + `1k ohm`):** Connecting `C2 (10uF)` directly between Pins 1 and 8 sets LM386 gain to **200x**, which easily saturates when paired with the MAX4466. Placing a **`1k ohm` resistor in series with `C2`** sets a clean **~50x gain** (medium-high). If you ever see flat-topping at `0` or `4095`, remove `C2` + `1k` to drop gain to **20x** or switch `R_div1`/`R_div2` to `15k ohm` / `2k ohm`.

### D. Stage 3: Passive Low-Pass Filter & 1.65V ESP32 ADC Bias
| Component | Leg 1 | Leg 2 | Purpose |
|---|---|---|---|
| `C4` (`100uF 50V`) | LM386 Pin 5 (`+` leg) | Node `A` (`-` leg) | Blocks LM386 2.5V DC offset |
| `R_lpf` (`1k ohm`) | Node `A` | ESP32 `GPIO 34` | Forms RC low-pass filter (`fc ~ 1.59 kHz`) |
| `C_lpf` (`0.1uF` ceramic) | ESP32 `GPIO 34` | `GND` rail | Filters high-frequency hiss |
| `R_bias1` (`10k ohm`) | `+3.3V` rail | ESP32 `GPIO 34` | Pulls `GPIO 34` up toward 1.65V |
| `R_bias2` (`10k ohm`) | ESP32 `GPIO 34` | `GND` rail | Pulls `GPIO 34` down toward 1.65V |

---

## 4. Stethoscope Mechanical Coupling

1. Remove the earpieces/Y-tube or cut the rubber stethoscope tubing near the metal chestpiece.
2. **If your tubing is wide enough:** Push the **MAX4466 microphone capsule** (black felt side) into the open end of the rubber tube and seal it with heat-shrink tubing or melted/sealed glue.
3. **If your tubing is too narrow (our actual build):** Place the chestpiece/short stem directly over the black felt face of the MAX4466 (leaving a tiny air pocket so the tape does not crush the felt) and wrap **tape** tightly around the edges.
   - *Note on noise:* Because regular tape without heat-sealing/melting leaves tiny air gaps and flexes when held, ambient room sound and hand friction can leak in and lower BPM accuracy. For a permanent build, replace tape with heat-shrink tubing, hot glue, or a custom silicone coupler.
4. Make sure a **dual-sided chestpiece stem** is rotated to open the **flat diaphragm side** (the side you press against the chest).
5. Secure the **3 wires** (`VCC`, `GND`, `OUT`) with tape or a zip-tie for strain relief so wire movement does not rub against the microphone.

---

## 5. Initial Calibration Steps

1. **Power Check:** With ESP32 unplugged from USB, connect battery + buck converter and verify `5.0V` on `+5V` rail and `3.3V` on `+3.3V` rail.
2. **USB Debug Mode:** Disconnect the buck converter `+5V` from ESP32 `VIN`, plug ESP32 into your PC via USB, and open Serial Monitor (`115200` baud).
3. **Idle Baseline:** In quiet room conditions, raw ADC values should sit near **`2048`** (around `1.65V`).
4. **Gain Tuning:** Gently tap the stethoscope diaphragm while watching the Serial Plotter or Web Dashboard:
   - Use the tiny Phillips trimpot on the back of the **MAX4466** to adjust pre-amp sensitivity so taps produce clear swings without clipping.
   - If it still clips, remove `C2 (10uF)` from LM386 Pins 1 & 8 (or swap `R_div1`/`R_div2` from `10k/10k` to `15k/2k`).
