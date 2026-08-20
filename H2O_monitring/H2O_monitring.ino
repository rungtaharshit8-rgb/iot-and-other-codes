#define BLYNK_TEMPLATE_ID   "TMPL3f_kIgjOG"
#define BLYNK_TEMPLATE_NAME "Water Quality Monitering"
#define BLYNK_AUTH_TOKEN    "UVsXpzY4-bbaZmSLYJG1qJE1PdAz_ej7"


#include <BlynkSimpleEsp32.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>

// ── Pin Definitions ──────────────────────────────────────────
#define TDS_PIN       32
#define TURB_PIN      35
#define ONE_WIRE_BUS   4
#define SERVO_PIN     18
#define BUZZER_PIN    19

// ── I2C LCD ──────────────────────────────────────────────────
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ── Constants ────────────────────────────────────────────────
#define VREF          3.3f
#define ADC_RES       4095.0f
#define TURB_SAMPLES  10

// ── LCD Rotation ─────────────────────────────────────────────
#define LCD_SCREENS   4
#define LCD_ROTATE_MS 3000

// ── Alert Thresholds ─────────────────────────────────────────
#define TDS_LIMIT     500.0f
#define TEMP_LIMIT     30.0f
#define TURB_LIMIT      5.0f
#define WQI_LIMIT      40.0f
#define WQI_CRITICAL   25.0f

// ── Notification Cooldown ────────────────────────────────────
#define NOTIFY_COOLDOWN 60000UL

// ── Buzzer Beep Patterns ──────────────────────────────────────
//  VALVE  → rapid double-beep when V4 switch is ON
//  POOR   → slow beep when WQI < 50
//  ALERT  → fast beep when WQI < 25
#define BUZZER_VALVE_ON    200   // ms - V4 pressed buzzer
#define BUZZER_VALVE_OFF   200   // ms - V4 pressed buzzer
#define BUZZER_POOR_ON     500   // ms - WQI poor
#define BUZZER_POOR_OFF    500   // ms - WQI poor
#define BUZZER_ALERT_ON    100   // ms - WQI critical
#define BUZZER_ALERT_OFF   100   // ms - WQI critical

// ── Buzzer Mode Enum ──────────────────────────────────────────
enum BuzzerMode {
  BUZZ_OFF      = 0,   // silent
  BUZZ_POOR     = 1,   // WQI < 50  → slow
  BUZZ_CRITICAL = 2,   // WQI < 25  → fast
  BUZZ_VALVE    = 3    // V4 ON     → rapid (highest priority)
};

// ── WiFi ─────────────────────────────────────────────────────
char ssid[] = "Lo Beta";
char pass[] = "12345687";

// ── Sensor Values ────────────────────────────────────────────
float IONSense     = 0;
float ThermoSense  = 0;
float ClaritySense = 0;
float WQI          = 0;

// ── Notification Timestamps ───────────────────────────────────
unsigned long lastNotif_TDS  = 0;
unsigned long lastNotif_Temp = 0;
unsigned long lastNotif_Turb = 0;
unsigned long lastNotif_WQI  = 0;

// ── Turbidity Non-blocking Sampling ──────────────────────────
unsigned long turbSampleTimer = 0;
int           turbSampleCount = 0;
long          turbSum         = 0;
bool          turbReady       = false;

// ── Buzzer State ──────────────────────────────────────────────
BuzzerMode    buzzerMode      = BUZZ_OFF;
bool          buzzerState     = false;
unsigned long buzzerTimer     = 0;

// ── Valve / Servo State ───────────────────────────────────────
bool valveOpen = false;

// ── Objects ──────────────────────────────────────────────────
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);
Servo myServo;
BlynkTimer timer;

int lcdScreen = 0;

// ════════════════════════════════════════════════════════════
//  V4 → OPEN Switch
//  ON  → Servo 90°, CLOSE switch OFF, BUZZER starts rapid beep
//  OFF → Servo stays, BUZZER reverts to WQI-based mode
// ════════════════════════════════════════════════════════════
BLYNK_WRITE(V4) {
  int val = param.asInt();
  if (val == 1) {
    // ── Open valve ────────────────────────────────────────
    myServo.write(90);
    valveOpen  = true;
    buzzerMode = BUZZ_VALVE;     // ← buzzer ON while valve open
    Blynk.virtualWrite(V5, 0);  // auto OFF the CLOSE switch
    Serial.println("[SERVO]  Valve OPENED → 90°");
    Serial.println("[BUZZER] Valve mode → Rapid beep");
    lcd.clear();
    lcd.setCursor(0, 0); lcd.print("Valve Status:");
    lcd.setCursor(0, 1); lcd.print("*** OPEN ***");
  } else {
    // ── V4 turned OFF → revert buzzer to WQI mode ─────────
    valveOpen = false;
    // Let checkAlerts() re-evaluate WQI on next cycle
    // Force immediate re-check
    if (WQI < WQI_CRITICAL)     buzzerMode = BUZZ_CRITICAL;
    else if (WQI < WQI_LIMIT)   buzzerMode = BUZZ_POOR;
    else                        buzzerMode = BUZZ_OFF;
    Serial.println("[SERVO]  V4 OFF → buzzer reverted to WQI mode");
  }
}

// ════════════════════════════════════════════════════════════
//  V5 → CLOSE Switch
//  ON  → Servo 0°, OPEN switch OFF, BUZZER stops valve mode
//  OFF → ignored
// ════════════════════════════════════════════════════════════
BLYNK_WRITE(V5) {
  int val = param.asInt();
  if (val == 1) {
    // ── Close valve ───────────────────────────────────────
    myServo.write(0);
    valveOpen = false;
    Blynk.virtualWrite(V4, 0);  // auto OFF the OPEN switch

    // Stop valve buzzer → revert to WQI-based mode
    if (WQI < WQI_CRITICAL)     buzzerMode = BUZZ_CRITICAL;
    else if (WQI < WQI_LIMIT)   buzzerMode = BUZZ_POOR;
    else                        buzzerMode = BUZZ_OFF;

    Serial.println("[SERVO]  Valve CLOSED → 0°");
    Serial.println("[BUZZER] Valve closed → reverted to WQI mode");
    lcd.clear();
    lcd.setCursor(0, 0); lcd.print("Valve Status:");
    lcd.setCursor(0, 1); lcd.print("*** CLOSED ***");
  }
}

// ── Send Alert with Cooldown ──────────────────────────────────
void sendAlert(String msg, unsigned long &lastTime) {
  unsigned long now = millis();
  if (now - lastTime >= NOTIFY_COOLDOWN) {
    Blynk.logEvent("water_alert", msg);
    lastTime = now;
    Serial.println("[ALERT] " + msg);
  }
}

// ── Non-blocking Buzzer ───────────────────────────────────────
//  Reads buzzerMode and picks the right ON/OFF interval
//  BUZZ_VALVE    → 200ms/200ms  (rapid - valve open)
//  BUZZ_CRITICAL → 100ms/100ms  (fast   - WQI < 25)
//  BUZZ_POOR     → 500ms/500ms  (slow   - WQI < 50)
//  BUZZ_OFF      → silent
void handleBuzzer() {
  // ── Silent mode ───────────────────────────────────────────
  if (buzzerMode == BUZZ_OFF) {
    if (buzzerState) {
      digitalWrite(BUZZER_PIN, LOW);
      buzzerState = false;
    }
    return;
  }

  // ── Pick ON/OFF intervals based on mode ───────────────────
  unsigned long onTime, offTime;
  switch (buzzerMode) {
    case BUZZ_VALVE:
      onTime  = BUZZER_VALVE_ON;
      offTime = BUZZER_VALVE_OFF;
      break;
    case BUZZ_CRITICAL:
      onTime  = BUZZER_ALERT_ON;
      offTime = BUZZER_ALERT_OFF;
      break;
    case BUZZ_POOR:
    default:
      onTime  = BUZZER_POOR_ON;
      offTime = BUZZER_POOR_OFF;
      break;
  }

  unsigned long now      = millis();
  unsigned long interval = buzzerState ? onTime : offTime;
  if (now - buzzerTimer >= interval) {
    buzzerState = !buzzerState;
    digitalWrite(BUZZER_PIN, buzzerState ? HIGH : LOW);
    buzzerTimer = now;
  }
}

// ── Check Thresholds & Notify ─────────────────────────────────
void checkAlerts() {
  if (IONSense > TDS_LIMIT)
    sendAlert("High TDS: " + String(IONSense, 1) + " ppm (limit: " + String((int)TDS_LIMIT) + ")", lastNotif_TDS);

  if (ThermoSense > TEMP_LIMIT)
    sendAlert("High Temp: " + String(ThermoSense, 1) + " C (limit: " + String((int)TEMP_LIMIT) + "C)", lastNotif_Temp);

  if (ClaritySense > TURB_LIMIT)
    sendAlert("High Turbidity: " + String(ClaritySense, 1) + " NTU (limit: " + String((int)TURB_LIMIT) + ")", lastNotif_Turb);

  // ── WQI Buzzer — only update if valve switch is NOT active ─
  // Valve buzzer (BUZZ_VALVE) has highest priority and is set
  // inside BLYNK_WRITE(V4). WQI checks don't override it.
  if (buzzerMode != BUZZ_VALVE) {
    if (WQI < WQI_CRITICAL) {
      sendAlert("CRITICAL Water Quality! WQI: " + String(WQI, 1) + "/100", lastNotif_WQI);
      buzzerMode = BUZZ_CRITICAL;
      Serial.println("[BUZZER] CRITICAL → Fast beep!");

    } else if (WQI < WQI_LIMIT) {
      sendAlert("Poor Water Quality! WQI: " + String(WQI, 1) + "/100", lastNotif_WQI);
      buzzerMode = BUZZ_POOR;
      Serial.println("[BUZZER] POOR → Slow beep!");

    } else {
      buzzerMode = BUZZ_OFF;
    }
  }
}

// ── LCD Display ───────────────────────────────────────────────
void updateLCD() {
  lcd.clear();
  switch (lcdScreen) {
    case 0:
      lcd.setCursor(0, 0); lcd.print("TDS (ppm):");
      lcd.setCursor(0, 1); lcd.print(IONSense, 1); lcd.print(" ppm");
      if (IONSense > TDS_LIMIT) { lcd.setCursor(14, 1); lcd.print("!!"); }
      break;
    case 1:
      lcd.setCursor(0, 0); lcd.print("Temperature:");
      lcd.setCursor(0, 1); lcd.print(ThermoSense, 2); lcd.print(" C");
      if (ThermoSense > TEMP_LIMIT) { lcd.setCursor(14, 1); lcd.print("!!"); }
      break;
    case 2:
      lcd.setCursor(0, 0); lcd.print("Turbidity:");
      lcd.setCursor(0, 1); lcd.print(ClaritySense, 1); lcd.print(" NTU");
      if (ClaritySense > TURB_LIMIT) { lcd.setCursor(14, 1); lcd.print("!!"); }
      break;
    case 3:
      lcd.setCursor(0, 0); lcd.print("Water Quality:");
      lcd.setCursor(0, 1); lcd.print("WQI: "); lcd.print(WQI, 1); lcd.print("/100");
      if (WQI < WQI_LIMIT) { lcd.setCursor(14, 1); lcd.print("!!"); }
      break;
  }
  lcdScreen = (lcdScreen + 1) % LCD_SCREENS;
}

// ── Non-blocking Turbidity Sampling ───────────────────────────
void pollTurbidity() {
  unsigned long now = millis();
  if (turbSampleCount < TURB_SAMPLES) {
    if (now - turbSampleTimer >= 5) {
      turbSum += analogRead(TURB_PIN);
      turbSampleCount++;
      turbSampleTimer = now;
    }
  } else if (!turbReady) {
    float raw     = turbSum / (float)TURB_SAMPLES;
    float voltage = raw * VREF / ADC_RES;
    float ntu     = (-1120.4f * voltage * voltage
                    + 5742.3f * voltage
                    - 4352.9f) / 1000.0f;
    ClaritySense    = max(0.0f, ntu);
    turbReady       = true;
    turbSum         = 0;
    turbSampleCount = 0;
  }
}

// ── Main Data Function ────────────────────────────────────────
void sendData() {
  // ── TDS ──────────────────────────────────────────────────
  int   rawTDS  = analogRead(TDS_PIN);
  float voltTDS = rawTDS * VREF / ADC_RES;
  IONSense = (133.42f * voltTDS * voltTDS * voltTDS
            - 255.86f * voltTDS * voltTDS
            +  857.39f * voltTDS) * 0.5f;

  // ── Temperature ───────────────────────────────────────────
  sensors.requestTemperatures();
  float t = sensors.getTempCByIndex(0);
  if (t != DEVICE_DISCONNECTED_C) ThermoSense = t;

  // ── Trigger fresh turbidity collection ────────────────────
  turbReady       = false;
  turbSum         = 0;
  turbSampleCount = 0;

  // ── WQI Calculation ───────────────────────────────────────
  float tdsScore  = constrain(1.0f - (IONSense     / TDS_LIMIT),  0.0f, 1.0f);
  float tempScore = constrain(1.0f - (ThermoSense  / TEMP_LIMIT), 0.0f, 1.0f);
  float turbScore = constrain(1.0f - (ClaritySense / TURB_LIMIT), 0.0f, 1.0f);
  WQI = (tdsScore * 0.40f + tempScore * 0.20f + turbScore * 0.40f) * 100.0f;

  // ── Serial Monitor ────────────────────────────────────────
  Serial.println("─────────────────────────────");
  Serial.printf("TDS         : %.1f ppm\n",   IONSense);
  Serial.printf("Temperature : %.2f C\n",     ThermoSense);
  Serial.printf("Turbidity   : %.1f NTU\n",   ClaritySense);
  Serial.printf("WQI         : %.1f / 100\n", WQI);

  // ── Blynk Virtual Pins ────────────────────────────────────
  Blynk.virtualWrite(V0, IONSense);
  Blynk.virtualWrite(V1, ThermoSense);
  Blynk.virtualWrite(V2, WQI);
  Blynk.virtualWrite(V3, ClaritySense);

  checkAlerts();
}

// ── Setup ─────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);

  // ── Buzzer ────────────────────────────────────────────────
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // ── Servo (default: closed) ───────────────────────────────
  myServo.attach(SERVO_PIN);
  myServo.write(0);

  // ── LCD ───────────────────────────────────────────────────
  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0); lcd.print("Water Quality");
  lcd.setCursor(0, 1); lcd.print("Monitor v1.0");
  delay(2000);

  sensors.begin();
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // ── Sync both switches to OFF on boot ─────────────────────
  Blynk.virtualWrite(V4, 0);
  Blynk.virtualWrite(V5, 0);

  timer.setInterval(1000L,         sendData);
  timer.setInterval(LCD_ROTATE_MS, updateLCD);
}

// ── Loop ──────────────────────────────────────────────────────
void loop() {
  Blynk.run();
  timer.run();
  pollTurbidity();
  handleBuzzer();
}