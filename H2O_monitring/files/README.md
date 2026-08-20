# IoT Water Quality Monitor — ESP32
## Complete Setup Guide

---

## 📦 Required Libraries
Install all via **Arduino IDE → Tools → Manage Libraries**

| Library | Author | Version |
|---|---|---|
| PubSubClient | Nick O'Leary | ≥ 2.8 |
| OneWire | Paul Stoffregen | ≥ 2.3 |
| DallasTemperature | Miles Burton | ≥ 3.9 |
| ArduinoJson | Benoit Blanchon | ≥ 6.x |

---

## 🔌 Wiring Diagram

```
                        ESP32 DevKit V1
                    ┌───────────────────┐
                    │                   │
    pH Probe ───────┤ GPIO 34 (ADC)     │
  Turbidity ────────┤ GPIO 35 (ADC)     │
        TDS ────────┤ GPIO 32 (ADC)     │
    DS18B20 ────────┤ GPIO 4  (Digital) │
                    │                   │
      3.3V ─────────┤ 3.3V              │
        GND ────────┤ GND               │
                    └───────────────────┘
```

### pH Sensor (SEN0161 / Analog probe)
```
pH Board ──────────────────────────────────
  VCC ──────────────────────── 5V
  GND ──────────────────────── GND
  PO  ──── [10kΩ]──┬──[20kΩ]── GND
                   └────────── GPIO 34
          (Voltage divider: 5V → 3.3V)
```

### Turbidity Sensor (SEN0189)
```
Turbidity Board ───────────────────────────
  VCC ──────────────────────── 5V
  GND ──────────────────────── GND
  SIG ──── [10kΩ]──┬──[20kΩ]── GND
                   └────────── GPIO 35
```

### TDS Sensor (Gravity Analog TDS)
```
TDS Board ─────────────────────────────────
  VCC ──────────────────────── 3.3V
  GND ──────────────────────── GND
  SIG ──────────────────────── GPIO 32
        (Already 3.3V safe — no divider needed)
```

### DS18B20 Temperature (waterproof probe)
```
DS18B20 ────────────────────────────────────
  Red  (VCC)  ──────────────── 3.3V
  Black (GND) ──────────────── GND
  Yellow (DATA) ─────┬──────── GPIO 4
                     │
                  [4.7kΩ]
                     │
                   3.3V   ← Pull-up resistor (REQUIRED!)
```

---

## ⚙️ Configuration Steps

### Step 1 — Edit config.h
```cpp
#define WIFI_SSID  "your_wifi_name"
#define WIFI_PASS  "your_wifi_password"

// For beginners — use HiveMQ free public broker (no account needed):
#define MQTT_BROKER  "broker.hivemq.com"
#define MQTT_PORT    1883
```

### Step 2 — Select ESP32 Board in Arduino IDE
- Tools → Board → ESP32 Arduino → **ESP32 Dev Module**
- Tools → Port → select your COM/USB port
- Upload Speed: 115200

### Step 3 — Upload & Monitor
- Upload the sketch
- Open Serial Monitor at **115200 baud**
- You should see sensor readings every 30 seconds

---

## 📡 MQTT JSON Payload Format

Published to topic: `waterquality/esp32-water-01/data`

```json
{
  "device_id": "esp32-water-01",
  "timestamp": 45231,
  "sensors": {
    "ph": 7.12,
    "turbidity": 2.45,
    "tds": 185.3,
    "temperature": 24.6
  },
  "wqi": {
    "score": 82,
    "status": "Good",
    "ph_si": 97.4,
    "turbidity_si": 95.1,
    "tds_si": 86.3,
    "temp_si": 81.6
  }
}
```

---

## ☁️ Cloud Platform Setup

### Option A: ThingSpeak (FREE — Recommended for Beginners)
1. Create account at thingspeak.com
2. New Channel → add fields: pH, Turbidity, TDS, Temperature, WQI
3. My Profile → MQTT API Credentials
4. Update config.h:
```cpp
#define MQTT_BROKER  "mqtt3.thingspeak.com"
#define MQTT_USER    "your_thingspeak_mqtt_username"
#define MQTT_PASS    "your_thingspeak_mqtt_password"
#define MQTT_CLIENT_ID "your_thingspeak_client_id"
```
5. Change topic to: `channels/CHANNEL_ID/publish`

### Option B: HiveMQ Cloud (FREE 10k messages/month)
1. Sign up at hivemq.com/mqtt-cloud-broker
2. Create free cluster
3. Get broker URL (e.g., abc123.s1.eu.hivemq.cloud)
4. Update MQTT_BROKER, MQTT_USER, MQTT_PASS in config.h
5. Change port to 8883 (TLS) or 1883

### Option C: Local Mosquitto (Raspberry Pi)
```bash
# On Raspberry Pi:
sudo apt install mosquitto mosquitto-clients
sudo systemctl enable mosquitto

# Subscribe to see data on Pi:
mosquitto_sub -t "waterquality/#" -v
```
Set MQTT_BROKER to your Pi's local IP (e.g., 192.168.1.50)

---

## 🔧 pH Calibration (Important!)

pH sensors drift over time. Calibrate monthly:

1. Dip probe in **pH 7 buffer solution**
2. Wait 2 minutes for stable reading
3. Send MQTT command to calibrate:
```json
{"cmd":"calibrate_ph","value":7.0}
```
Topic: `waterquality/esp32-water-01/cmd`

For 2-point calibration, also use pH 4 buffer and manually calculate:
```
slope     = (7.0 - 4.0) / (V_at_pH7 - V_at_pH4)
intercept = 7.0 - slope * V_at_pH7
```
Update PH_SLOPE and PH_INTERCEPT in config.h

---

## 💰 Bill of Materials

| Component | Model | Est. Cost (INR) |
|---|---|---|
| ESP32 DevKit V1 | 30-pin | ₹350–450 |
| pH Sensor | SEN0161 / Generic probe | ₹500–800 |
| Turbidity Sensor | SEN0189 / TS-300B | ₹300–500 |
| TDS Sensor | Gravity Analog TDS | ₹250–400 |
| Temperature | DS18B20 Waterproof | ₹100–200 |
| Resistors | 4.7kΩ, 10kΩ, 20kΩ pack | ₹50 |
| Enclosure | Waterproof IP65 box | ₹200–400 |
| **Total** | | **~₹1,800–2,800** |

---

## 📱 View Data on Your Phone

**MQTT Dashboard apps (free):**
- **IoT MQTT Panel** (Android) — easy setup
- **MQTT Explorer** (Windows/Mac) — best for debugging
- **Blynk** — beautiful mobile dashboard

Connect to same MQTT broker and subscribe to:
`waterquality/esp32-water-01/data`
