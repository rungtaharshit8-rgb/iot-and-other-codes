/*
 * config.h — WiFi, MQTT & Hardware Configuration
 * ================================================
 * Edit ONLY this file to set up your device.
 * Never commit this file with real credentials to git!
 */

#pragma once

// ── WiFi Credentials ─────────────────────────────────────────
#define WIFI_SSID   "YOUR_WIFI_NAME"
#define WIFI_PASS   "YOUR_WIFI_PASSWORD"

// ── MQTT Broker Settings ─────────────────────────────────────
// Option A: ThingSpeak (free)
//   Broker: mqtt3.thingspeak.com  Port: 1883
//   Get credentials from thingspeak.com → My Profile → MQTT API
//
// Option B: Public test broker (no account needed — for testing only)
//   Broker: broker.hivemq.com  Port: 1883
//
// Option C: AWS IoT Core
//   Use port 8883 with TLS certificates (see AWS IoT docs)
//
// Option D: Local Mosquitto broker
//   Broker: 192.168.1.X  Port: 1883 (your Pi/PC IP)

#define MQTT_BROKER     "broker.hivemq.com"  // Change to your broker
#define MQTT_PORT       1883
#define MQTT_CLIENT_ID  "esp32-water-01"     // Unique device ID

// Comment these out if your broker has no authentication
#define MQTT_USER       "your_mqtt_username"
#define MQTT_PASS       "your_mqtt_password"

// ── MQTT Topics ───────────────────────────────────────────────
// Data flows:  ESP32 → [MQTT_TOPIC_DATA]   → Cloud
// Alerts:      ESP32 → [MQTT_TOPIC_ALERT]  → Cloud / App
// Commands:    Cloud → [MQTT_TOPIC_CMD]    → ESP32
// Status:      ESP32 → [MQTT_TOPIC_STATUS] → Cloud

#define MQTT_TOPIC_DATA   "waterquality/esp32-water-01/data"
#define MQTT_TOPIC_ALERT  "waterquality/esp32-water-01/alert"
#define MQTT_TOPIC_CMD    "waterquality/esp32-water-01/cmd"
#define MQTT_TOPIC_STATUS "waterquality/esp32-water-01/status"

// ── Sensor GPIO Pins ─────────────────────────────────────────
// Analog pins — must be ADC1 on ESP32 (GPIO 32–39)
// Note: ADC2 pins (GPIO 0,2,4,12-15,25-27) conflict with WiFi!
#define PIN_PH          34    // Analog — pH probe
#define PIN_TURBIDITY   35    // Analog — turbidity sensor
#define PIN_TDS         32    // Analog — TDS sensor

// Digital pin — DS18B20 one-wire bus
#define PIN_TEMP        4     // Digital — DS18B20 (needs 4.7kΩ pullup to 3.3V)

// ── ADC Reference Voltage ─────────────────────────────────────
// ESP32 ADC is 12-bit: 0–4095 maps to 0–3.3V
// If using 5V sensors, add a voltage divider (10kΩ + 20kΩ)
#define ADC_VREF        3.3f  // Volts
#define ADC_RESOLUTION  4095.0f

// ── Sampling Configuration ────────────────────────────────────
#define READING_INTERVAL  30000UL   // ms between readings (30 seconds)
#define ADC_SAMPLES       10        // Number of ADC reads to average (reduces noise)

// ── pH Calibration ────────────────────────────────────────────
// Calibrate with pH 4 and pH 7 buffer solutions.
// Measure raw voltage at each buffer, then fill in below.
// Formula: pH = slope * voltage + intercept
//
// Default values work with most DFRobot pH probes at 25°C.
// Re-calibrate every 1–2 months.
#define PH_SLOPE        -5.70f   // Adjust after calibration
#define PH_INTERCEPT    21.34f   // Adjust after calibration

// ── Turbidity Calibration ─────────────────────────────────────
// SEN0189 outputs ~4.2V in clear water, drops with turbidity.
// 0 NTU ≈ 4.2V,  ~100 NTU ≈ 2.5V (approximate — varies by sensor)
#define TURBIDITY_CLEAR_VOLTAGE   4.2f   // Voltage in clear water
#define TURBIDITY_MAX_NTU         100.0f

// ── TDS Calibration ───────────────────────────────────────────
// Temperature coefficient for TDS compensation
#define TDS_TEMP_COEFFICIENT      0.02f  // 2% per °C
#define TDS_K_VALUE               1.0f   // Cell constant (adjust if needed)
