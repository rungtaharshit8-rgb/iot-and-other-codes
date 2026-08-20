/*
 * ============================================================
 *  IoT Water Quality Monitor — ESP32
 *  Sensors : pH | Turbidity | TDS | DS18B20 Temperature
 *  Protocol: MQTT (PubSubClient) over WiFi
 *  Cloud   : ThingSpeak / AWS IoT / any MQTT broker
 * ============================================================
 *
 *  Wiring Summary:
 *  ┌──────────────────┬──────────────┬───────────────┐
 *  │ Sensor           │ ESP32 Pin    │ Notes         │
 *  ├──────────────────┼──────────────┼───────────────┤
 *  │ pH Probe (SEN0161)│ GPIO 34 (A) │ Analog 0-5V   │
 *  │ Turbidity (SEN0189)│ GPIO 35 (A)│ Analog 0-4.5V │
 *  │ TDS Sensor       │ GPIO 32 (A) │ Analog 0-3.3V │
 *  │ DS18B20 Temp     │ GPIO 4  (D) │ 1-Wire + 4.7kΩ│
 *  │ All VCC          │ 3.3V / 5V   │ Check sensor  │
 *  │ All GND          │ GND         │               │
 *  └──────────────────┴──────────────┴───────────────┘
 *
 *  Libraries Required (install via Arduino Library Manager):
 *  - PubSubClient       by Nick O'Leary
 *  - OneWire            by Paul Stoffregen
 *  - DallasTemperature  by Miles Burton
 *  - ArduinoJson        by Benoit Blanchon
 * ============================================================
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <ArduinoJson.h>
#include "config.h"
#include "sensors.h"
#include "wqi.h"

// ── WiFi & MQTT clients ──────────────────────────────────────
WiFiClient   espClient;
PubSubClient mqtt(espClient);

// ── Timing ───────────────────────────────────────────────────
unsigned long lastReadTime    = 0;
unsigned long lastMQTTAttempt = 0;

// ── Setup ─────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println(F("\n=== IoT Water Quality Monitor ==="));

  sensors_init();
  wifi_connect();

  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setCallback(mqtt_callback);
  mqtt.setBufferSize(512);

  Serial.println(F("Setup complete. Starting readings..."));
}

// ── Main Loop ─────────────────────────────────────────────────
void loop() {
  // Keep MQTT alive
  if (!mqtt.connected()) {
    unsigned long now = millis();
    if (now - lastMQTTAttempt > 5000) {
      lastMQTTAttempt = now;
      mqtt_reconnect();
    }
  }
  mqtt.loop();

  // Read sensors every READING_INTERVAL ms
  unsigned long now = millis();
  if (now - lastReadTime >= READING_INTERVAL) {
    lastReadTime = now;

    SensorData data = read_all_sensors();
    print_readings(data);

    WQIResult result = compute_wqi(data);
    print_wqi(result);

    publish_data(data, result);
  }
}

// ── WiFi Connect ──────────────────────────────────────────────
void wifi_connect() {
  Serial.printf("Connecting to WiFi: %s", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  int retries = 0;
  while (WiFi.status() != WL_CONNECTED && retries < 30) {
    delay(500);
    Serial.print(".");
    retries++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\n✔ WiFi connected! IP: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println(F("\n✘ WiFi failed — running in offline mode"));
  }
}

// ── MQTT Reconnect ────────────────────────────────────────────
void mqtt_reconnect() {
  Serial.printf("Connecting to MQTT broker: %s ...", MQTT_BROKER);

  bool connected = false;

  #ifdef MQTT_USER
    connected = mqtt.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASS);
  #else
    connected = mqtt.connect(MQTT_CLIENT_ID);
  #endif

  if (connected) {
    Serial.println(F(" connected!"));
    mqtt.subscribe(MQTT_TOPIC_CMD);   // subscribe for remote commands
    // Publish online status
    mqtt.publish(MQTT_TOPIC_STATUS, "{\"status\":\"online\"}", true);
  } else {
    Serial.printf(" failed (rc=%d). Retrying in 5s\n", mqtt.state());
  }
}

// ── MQTT Incoming Message Callback ───────────────────────────
void mqtt_callback(char* topic, byte* payload, unsigned int len) {
  payload[len] = '\0';
  String msg = String((char*)payload);
  Serial.printf("[CMD] topic=%s msg=%s\n", topic, msg.c_str());

  // Example: {"cmd":"calibrate_ph","value":7.0}
  StaticJsonDocument<128> doc;
  if (!deserializeJson(doc, msg)) {
    String cmd = doc["cmd"] | "";
    if (cmd == "calibrate_ph") {
      float ref = doc["value"] | 7.0f;
      calibrate_ph(ref);
    } else if (cmd == "reset") {
      ESP.restart();
    }
  }
}

// ── Publish Sensor Data + WQI via MQTT ───────────────────────
void publish_data(const SensorData& d, const WQIResult& w) {
  if (!mqtt.connected()) return;

  // Build JSON payload
  StaticJsonDocument<384> doc;
  doc["device_id"]   = MQTT_CLIENT_ID;
  doc["timestamp"]   = millis();

  JsonObject sensors = doc.createNestedObject("sensors");
  sensors["ph"]          = round2(d.ph);
  sensors["turbidity"]   = round2(d.turbidity);
  sensors["tds"]         = round2(d.tds);
  sensors["temperature"] = round2(d.temperature);

  JsonObject wqi_obj = doc.createNestedObject("wqi");
  wqi_obj["score"]  = w.score;
  wqi_obj["status"] = w.status;
  wqi_obj["ph_si"]        = round2(w.ph_si);
  wqi_obj["turbidity_si"] = round2(w.turbidity_si);
  wqi_obj["tds_si"]       = round2(w.tds_si);
  wqi_obj["temp_si"]      = round2(w.temp_si);

  char buffer[384];
  size_t len = serializeJson(doc, buffer);

  if (mqtt.publish(MQTT_TOPIC_DATA, buffer, len)) {
    Serial.println(F("✔ Published to MQTT"));
  } else {
    Serial.println(F("✘ MQTT publish failed"));
  }

  // Separate alert topic if poor quality
  if (w.score < 50) {
    StaticJsonDocument<128> alert;
    alert["alert"]  = true;
    alert["wqi"]    = w.score;
    alert["status"] = w.status;
    char alertBuf[128];
    serializeJson(alert, alertBuf);
    mqtt.publish(MQTT_TOPIC_ALERT, alertBuf);
    Serial.println(F("⚠ Alert published!"));
  }
}

// ── Helper: round to 2 decimal places ────────────────────────
float round2(float val) {
  return roundf(val * 100.0f) / 100.0f;
}

// ── Serial Print Helpers ──────────────────────────────────────
void print_readings(const SensorData& d) {
  Serial.println(F("\n--- Sensor Readings ---"));
  Serial.printf("  pH          : %.2f\n",  d.ph);
  Serial.printf("  Turbidity   : %.2f NTU\n", d.turbidity);
  Serial.printf("  TDS         : %.2f mg/L\n", d.tds);
  Serial.printf("  Temperature : %.2f °C\n",  d.temperature);
}

void print_wqi(const WQIResult& r) {
  Serial.println(F("--- WQI Result ---"));
  Serial.printf("  Score  : %d\n", r.score);
  Serial.printf("  Status : %s\n", r.status);
  Serial.printf("  Sub-indices: pH=%.1f Turb=%.1f TDS=%.1f Temp=%.1f\n",
                r.ph_si, r.turbidity_si, r.tds_si, r.temp_si);
}
