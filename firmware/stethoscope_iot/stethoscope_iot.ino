/*
 * IoT-Based Stethoscope Firmware (ESP32-DEVKIT-V1)
 * Hardware: MAX4466 Mic Module -> LM386 Amplifier -> 1k+0.1uF LPF -> 10k+10k 1.65V Bias -> GPIO 34
 * Features:
 *   - 2000 Hz 12-bit ADC sampling on GPIO 34
 *   - Real-time DC offset removal & 2nd-order Butterworth Low-Pass Filter
 *   - Adaptive peak detection for live Heart Rate (BPM)
 *   - Self-hosted Wi-Fi Web Dashboard (live PCG waveform, BPM, WAV recorder & playback)
 */

#include <WiFi.h>
#include <WebServer.h>
#include <math.h>

// -------------------- Configuration --------------------
#define AUDIO_PIN       34
#define SAMPLE_RATE_HZ  2000
#define SAMPLE_PERIOD_US (1000000UL / SAMPLE_RATE_HZ)

// Wi-Fi Access Point (standalone hotspot, works anywhere)
const char* AP_SSID = "IoT-Stethoscope";
const char* AP_PASS = "stethoscope";

// Optional: Set your local Wi-Fi credentials to also connect as a station
const char* STA_SSID = "";
const char* STA_PASS = "";

// Set to 1 to print filtered samples to USB Serial for Arduino Serial Plotter
#define ENABLE_SERIAL_PLOTTER 0

// -------------------- Filter & DSP State --------------------
enum FilterMode {
  MODE_HEART = 0, // 150 Hz low-pass (S1/S2 heart sounds)
  MODE_LUNG  = 1, // 600 Hz low-pass (lung/breath sounds)
  MODE_RAW   = 2  // DC-removed raw signal
};

volatile FilterMode currentMode = MODE_HEART;

struct BiquadFilter {
  float b0, b1, b2, a1, a2;
  float x1, x2, y1, y2;

  void configureLowPass(float cutoffHz, float sampleRateHz) {
    float w0 = 2.0f * (float)M_PI * cutoffHz / sampleRateHz;
    float cosW0 = cosf(w0);
    float sinW0 = sinf(w0);
    float alpha = sinW0 / (2.0f * 0.70710678f); // Butterworth Q = 1/sqrt(2)
    float a0 = 1.0f + alpha;

    b0 = ((1.0f - cosW0) * 0.5f) / a0;
    b1 = (1.0f - cosW0) / a0;
    b2 = b0;
    a1 = (-2.0f * cosW0) / a0;
    a2 = (1.0f - alpha) / a0;
    reset();
  }

  void configureHighPass(float cutoffHz, float sampleRateHz) {
    float w0 = 2.0f * (float)M_PI * cutoffHz / sampleRateHz;
    float cosW0 = cosf(w0);
    float sinW0 = sinf(w0);
    float alpha = sinW0 / (2.0f * 0.70710678f); // Butterworth Q = 1/sqrt(2)
    float a0 = 1.0f + alpha;

    b0 = ((1.0f + cosW0) * 0.5f) / a0;
    b1 = -(1.0f + cosW0) / a0;
    b2 = b0;
    a1 = (-2.0f * cosW0) / a0;
    a2 = (1.0f - alpha) / a0;
    reset();
  }

  void reset() {
    x1 = x2 = y1 = y2 = 0.0f;
  }

  float process(float x) {
    float y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
    x2 = x1;
    x1 = x;
    y2 = y1;
    y1 = y;
    return y;
  }
};

BiquadFilter lpf;
BiquadFilter hpf;
float dcEstimate = 2048.0f;

// -------------------- BPM Detection State --------------------
float fastEnv = 0.0f;
float slowEnv = 20.0f;
bool inPeak = false;
unsigned long lastBeatMs = 0;
const unsigned long REFRACTORY_MS = 400; // Min 400ms between beats (~150 BPM max, avoids S1/S2 double-count)
float bpmHistory[4] = {0, 0, 0, 0};
uint8_t bpmHistIdx = 0;
uint8_t bpmHistCount = 0;
volatile uint16_t currentBpm = 0;
volatile uint16_t currentRms = 0;
float rmsAccum = 0.0f;
uint16_t rmsCount = 0;

// -------------------- Ring Buffer for Web Streaming --------------------
#define RING_SIZE 4096
int16_t ringBuf[RING_SIZE];
volatile uint32_t writeSeq = 0;

WebServer server(80);
unsigned long lastSampleUs = 0;

// -------------------- Embedded Web Dashboard --------------------
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>IoT Stethoscope Monitor</title>
  <style>
    :root {
      --bg: #0b111e;
      --card: #131c2e;
      --border: #23324d;
      --text: #e6edf7;
      --muted: #8b9bb4;
      --accent: #38bdf8;
      --heart: #f43f5e;
      --green: #22c55e;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
      background: var(--bg);
      color: var(--text);
      padding: 16px;
      max-width: 1000px;
      margin: 0 auto;
    }
    header {
      display: flex;
      justify-content: space-between;
      align-items: center;
      flex-wrap: wrap;
      gap: 12px;
      margin-bottom: 16px;
    }
    h1 { font-size: 1.35rem; font-weight: 600; }
    .badge {
      font-size: 0.8rem;
      padding: 4px 10px;
      border-radius: 999px;
      background: #1e293b;
      border: 1px solid var(--border);
      color: var(--muted);
    }
    .badge.live { color: var(--green); border-color: #166534; }
    .grid {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(180px, 1fr));
      gap: 12px;
      margin-bottom: 16px;
    }
    .card {
      background: var(--card);
      border: 1px solid var(--border);
      border-radius: 12px;
      padding: 14px 16px;
    }
    .label { font-size: 0.78rem; color: var(--muted); text-transform: uppercase; letter-spacing: 0.05em; }
    .value { font-size: 2rem; font-weight: 700; margin-top: 4px; }
    .bpm-val { color: var(--heart); }
    canvas {
      width: 100%;
      height: 300px;
      background: #070b14;
      border: 1px solid var(--border);
      border-radius: 12px;
      display: block;
      margin-bottom: 16px;
    }
    .controls {
      display: flex;
      flex-wrap: wrap;
      gap: 10px;
      align-items: center;
    }
    button, select {
      background: #1e293b;
      color: var(--text);
      border: 1px solid var(--border);
      border-radius: 8px;
      padding: 9px 14px;
      font-size: 0.9rem;
      cursor: pointer;
    }
    button:hover { border-color: var(--accent); }
    button.recording { background: #7f1d1d; border-color: var(--heart); color: #fff; }
    button:disabled { opacity: 0.45; cursor: not-allowed; }
    .slider-wrap {
      display: flex;
      align-items: center;
      gap: 8px;
      margin-left: auto;
      font-size: 0.85rem;
      color: var(--muted);
    }
    audio { width: 100%; margin-top: 12px; display: none; }
  </style>
</head>
<body>
  <header>
    <h1>IoT Stethoscope (PCG Monitor)</h1>
    <span id="status" class="badge">Connecting...</span>
  </header>

  <div class="grid">
    <div class="card">
      <div class="label">Heart Rate</div>
      <div class="value bpm-val"><span id="bpm">--</span> <small style="font-size:0.9rem;font-weight:400;">BPM</small></div>
    </div>
    <div class="card">
      <div class="label">Signal Level (RMS)</div>
      <div class="value" id="rms">0</div>
    </div>
    <div class="card">
      <div class="label">Sample Rate</div>
      <div class="value">2000 <small style="font-size:0.9rem;font-weight:400;">Hz</small></div>
    </div>
  </div>

  <canvas id="wave" width="960" height="300"></canvas>

  <div class="card">
    <div class="controls">
      <select id="mode" onchange="setMode(this.value)">
        <option value="0">Heart Mode (150 Hz LPF)</option>
        <option value="1">Lung / Wide (600 Hz LPF)</option>
        <option value="2">Raw (DC Removed)</option>
      </select>
      <button id="recBtn" onclick="toggleRecord()">Record Audio</button>
      <button id="dlBtn" onclick="downloadWav()" disabled>Download WAV</button>
      <div class="slider-wrap">
        <label for="gain">Display Gain:</label>
        <input id="gain" type="range" min="1" max="15" step="0.5" value="3">
      </div>
    </div>
    <audio id="player" controls></audio>
  </div>

  <script>
    const canvas = document.getElementById('wave');
    const ctx = canvas.getContext('2d');
    const MAX_POINTS = 2000; // 1 second visible window at 2000 Hz
    const waveBuf = new Float32Array(MAX_POINTS);
    let lastSeq = 0;
    let isRecording = false;
    let recordedChunks = [];
    let wavBlob = null;

    async function setMode(m) {
      await fetch('/mode?m=' + m);
    }

    function toggleRecord() {
      const btn = document.getElementById('recBtn');
      const dlBtn = document.getElementById('dlBtn');
      const player = document.getElementById('player');
      if (!isRecording) {
        recordedChunks = [];
        wavBlob = null;
        isRecording = true;
        btn.textContent = 'Stop Recording';
        btn.classList.add('recording');
        dlBtn.disabled = true;
        player.style.display = 'none';
      } else {
        isRecording = false;
        btn.textContent = 'Record Audio';
        btn.classList.remove('recording');
        if (recordedChunks.length > 0) {
          wavBlob = encodeWav(recordedChunks, 2000);
          player.src = URL.createObjectURL(wavBlob);
          player.style.display = 'block';
          dlBtn.disabled = false;
        }
      }
    }

    function downloadWav() {
      if (!wavBlob) return;
      const a = document.createElement('a');
      a.href = URL.createObjectURL(wavBlob);
      a.download = 'stethoscope_' + Date.now() + '.wav';
      a.click();
    }

    function encodeWav(samples, sampleRate) {
      let totalLen = 0;
      for (const c of samples) totalLen += c.length;
      const buffer = new ArrayBuffer(44 + totalLen * 2);
      const view = new DataView(buffer);

      const writeStr = (off, str) => {
        for (let i = 0; i < str.length; i++) view.setUint8(off + i, str.charCodeAt(i));
      };
      writeStr(0, 'RIFF');
      view.setUint32(4, 36 + totalLen * 2, true);
      writeStr(8, 'WAVE');
      writeStr(12, 'fmt ');
      view.setUint32(16, 16, true);
      view.setUint16(20, 1, true);
      view.setUint16(22, 1, true);
      view.setUint32(24, sampleRate, true);
      view.setUint32(28, sampleRate * 2, true);
      view.setUint16(32, 2, true);
      view.setUint16(34, 16, true);
      writeStr(36, 'data');
      view.setUint32(40, totalLen * 2, true);

      let offset = 44;
      for (const chunk of samples) {
        for (let i = 0; i < chunk.length; i++) {
          // Scale 12-bit centered sample up for audible 16-bit WAV playback
          let s = Math.max(-32768, Math.min(32767, chunk[i] * 16));
          view.setInt16(offset, s, true);
          offset += 2;
        }
      }
      return new Blob([view], { type: 'audio/wav' });
    }

    function drawWave() {
      const w = canvas.width;
      const h = canvas.height;
      const gain = parseFloat(document.getElementById('gain').value);

      ctx.fillStyle = '#070b14';
      ctx.fillRect(0, 0, w, h);

      // Subtle grid
      ctx.strokeStyle = '#132036';
      ctx.lineWidth = 1;
      for (let x = 0; x < w; x += 60) {
        ctx.beginPath(); ctx.moveTo(x, 0); ctx.lineTo(x, h); ctx.stroke();
      }
      for (let y = 0; y < h; y += 50) {
        ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(w, y); ctx.stroke();
      }

      // Center zero line
      ctx.strokeStyle = '#23324d';
      ctx.beginPath(); ctx.moveTo(0, h / 2); ctx.lineTo(w, h / 2); ctx.stroke();

      // Waveform
      ctx.strokeStyle = '#38bdf8';
      ctx.lineWidth = 2;
      ctx.beginPath();
      for (let i = 0; i < MAX_POINTS; i++) {
        const x = (i / (MAX_POINTS - 1)) * w;
        const y = (h / 2) - (waveBuf[i] * gain * 0.08);
        if (i === 0) ctx.moveTo(x, y);
        else ctx.lineTo(x, y);
      }
      ctx.stroke();
    }

    async function pollData() {
      const statusEl = document.getElementById('status');
      try {
        const res = await fetch('/data?since=' + lastSeq);
        if (!res.ok) throw new Error('HTTP ' + res.status);
        const buf = await res.arrayBuffer();
        if (buf.byteLength >= 8) {
          const dv = new DataView(buf);
          const seq = dv.getUint32(0, true);
          const bpm = dv.getUint16(4, true);
          const rms = dv.getUint16(6, true);
          const count = (buf.byteLength - 8) / 2;

          document.getElementById('bpm').textContent = bpm > 0 ? bpm : '--';
          document.getElementById('rms').textContent = rms;
          statusEl.textContent = 'Live';
          statusEl.classList.add('live');

          if (count > 0) {
            const incoming = new Int16Array(buf, 8, count);
            if (count >= MAX_POINTS) {
              waveBuf.set(incoming.subarray(count - MAX_POINTS));
            } else {
              waveBuf.copyWithin(0, count);
              waveBuf.set(incoming, MAX_POINTS - count);
            }
            if (isRecording) {
              recordedChunks.push(new Int16Array(incoming));
            }
            drawWave();
          }
          lastSeq = seq;
        }
      } catch (e) {
        statusEl.textContent = 'Reconnecting...';
        statusEl.classList.remove('live');
      }
      setTimeout(pollData, 50);
    }

    drawWave();
    pollData();
  </script>
</body>
</html>
)rawliteral";

// -------------------- HTTP Handlers --------------------
void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleMode() {
  if (server.hasArg("m")) {
    int m = server.arg("m").toInt();
    if (m == MODE_HEART) {
      hpf.configureHighPass(25.0f, SAMPLE_RATE_HZ);
      lpf.configureLowPass(150.0f, SAMPLE_RATE_HZ);
      currentMode = MODE_HEART;
    } else if (m == MODE_LUNG) {
      hpf.configureHighPass(25.0f, SAMPLE_RATE_HZ);
      lpf.configureLowPass(600.0f, SAMPLE_RATE_HZ);
      currentMode = MODE_LUNG;
    } else {
      hpf.reset();
      lpf.reset();
      currentMode = MODE_RAW;
    }
  }
  server.send(200, "text/plain", "OK");
}

void handleData() {
  uint32_t since = 0;
  if (server.hasArg("since")) {
    since = (uint32_t)strtoul(server.arg("since").c_str(), nullptr, 10);
  }

  uint32_t head = writeSeq;
  uint32_t avail = head - since;
  if (since == 0 || avail > 512) {
    avail = 256; // Initial sync or catch-up cap
    if (head < avail) avail = head;
  }

  // Packet: [uint32 seq][uint16 bpm][uint16 rms][int16 samples...]
  const size_t headerSize = 8;
  uint8_t packet[headerSize + 512 * sizeof(int16_t)];

  memcpy(packet, &head, 4);
  uint16_t bpmSnap = currentBpm;
  uint16_t rmsSnap = currentRms;
  memcpy(packet + 4, &bpmSnap, 2);
  memcpy(packet + 6, &rmsSnap, 2);

  uint32_t startSeq = head - avail;
  for (uint32_t i = 0; i < avail; i++) {
    int16_t sample = ringBuf[(startSeq + i) % RING_SIZE];
    memcpy(packet + headerSize + i * 2, &sample, 2);
  }

  server.send_P(200, "application/octet-stream", (const char*)packet, headerSize + avail * 2);
}

// -------------------- Setup & Sampling Loop --------------------
void setup() {
  Serial.begin(115200);
  delay(500);

  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  hpf.configureHighPass(25.0f, SAMPLE_RATE_HZ);
  lpf.configureLowPass(150.0f, SAMPLE_RATE_HZ);

  // Start Wi-Fi AP (and optional STA)
  if (strlen(STA_SSID) > 0) {
    WiFi.mode(WIFI_AP_STA);
    WiFi.begin(STA_SSID, STA_PASS);
    Serial.print("Connecting to Wi-Fi");
    for (int i = 0; i < 20 && WiFi.status() != WL_CONNECTED; i++) {
      delay(250);
      Serial.print(".");
    }
    Serial.println();
    if (WiFi.status() == WL_CONNECTED) {
      Serial.print("Station IP: ");
      Serial.println(WiFi.localIP());
    }
  } else {
    WiFi.mode(WIFI_AP);
  }

  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.print("AP SSID: ");
  Serial.println(AP_SSID);
  Serial.print("Dashboard URL: http://");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/mode", handleMode);
  server.on("/data", handleData);
  server.begin();

  lastSampleUs = micros();
}

void processSample(int raw) {
  // 1. Remove DC offset (~2048 from 10k+10k 1.65V bias)
  dcEstimate += (raw - dcEstimate) * 0.005f;
  float ac = (float)raw - dcEstimate;

  // 2. Apply selected filter (25-150 Hz Heart, 25-600 Hz Lung, or Raw)
  float filtered = (currentMode == MODE_RAW) ? ac : lpf.process(hpf.process(ac));

  // 3. Push to ring buffer
  int16_t outVal = (int16_t)constrain((int)filtered, -2048, 2048);
  ringBuf[writeSeq % RING_SIZE] = outVal;
  writeSeq++;

  // 4. Update RMS (every 200 samples = 100 ms)
  rmsAccum += filtered * filtered;
  rmsCount++;
  if (rmsCount >= 200) {
    currentRms = (uint16_t)sqrtf(rmsAccum / rmsCount);
    rmsAccum = 0.0f;
    rmsCount = 0;
  }

  // 5. Rising-edge envelope peak detection for BPM
  float absVal = fabsf(filtered);
  fastEnv = fastEnv * 0.96f + absVal * 0.04f;
  slowEnv = slowEnv * 0.9985f + absVal * 0.0015f;
  float threshold = max(slowEnv * 1.55f, 18.0f);

  unsigned long nowMs = millis();
  if (fastEnv > threshold) {
    if (!inPeak && (nowMs - lastBeatMs) > REFRACTORY_MS) {
      if (lastBeatMs != 0) {
        unsigned long interval = nowMs - lastBeatMs;
        if (interval >= 400 && interval <= 1500) { // 40 - 150 BPM valid range
          float instantBpm = 60000.0f / (float)interval;
          bpmHistory[bpmHistIdx] = instantBpm;
          bpmHistIdx = (bpmHistIdx + 1) % 4;
          if (bpmHistCount < 4) bpmHistCount++;

          float sum = 0.0f;
          for (uint8_t i = 0; i < bpmHistCount; i++) sum += bpmHistory[i];
          currentBpm = (uint16_t)(sum / bpmHistCount);
        }
      }
      lastBeatMs = nowMs;
      inPeak = true;
    }
  } else if (fastEnv < threshold * 0.8f) {
    inPeak = false;
  }

  if (lastBeatMs != 0 && (nowMs - lastBeatMs) > 2500) {
    currentBpm = 0;
    bpmHistCount = 0;
  }

#if ENABLE_SERIAL_PLOTTER
  static uint8_t decimate = 0;
  if (++decimate >= 4) { // 500 Hz to Serial Plotter so it doesn't stall Wi-Fi
    decimate = 0;
    Serial.println(outVal);
  }
#endif
}

void loop() {
  unsigned long nowUs = micros();
  if ((nowUs - lastSampleUs) >= SAMPLE_PERIOD_US) {
    lastSampleUs += SAMPLE_PERIOD_US;
    // Catch up if delayed by Wi-Fi stack
    if ((nowUs - lastSampleUs) > SAMPLE_PERIOD_US * 4) {
      lastSampleUs = nowUs;
    }
    int raw = analogRead(AUDIO_PIN);
    processSample(raw);
  }

  server.handleClient();
}
