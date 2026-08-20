/*
 * sensors.h — Sensor Reading & Calibration
 * ==========================================
 * Handles: pH, Turbidity, TDS, DS18B20 Temperature
 */

#pragma once
#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "config.h"

// ── Data Structure for all sensor readings ───────────────────
struct SensorData {
  float ph;
  float turbidity;   // NTU
  float tds;         // mg/L
  float temperature; // °C
  bool  temp_valid;
};

// ── One-Wire bus for DS18B20 ─────────────────────────────────
OneWire           oneWire(PIN_TEMP);
DallasTemperature tempSensor(&oneWire);

// ── pH calibration offset (adjusted via MQTT command) ────────
float ph_slope     = PH_SLOPE;
float ph_intercept = PH_INTERCEPT;

// ── Init all sensors ─────────────────────────────────────────
void sensors_init() {
  // Analog pins — ESP32 ADC
  analogReadResolution(12);          // 12-bit = 0-4095
  analogSetAttenuation(ADC_11db);    // Input range: 0–3.3V (use divider for 5V)

  // DS18B20
  tempSensor.begin();
  uint8_t deviceCount = tempSensor.getDeviceCount();
  Serial.printf("DS18B20 devices found: %d\n", deviceCount);
  tempSensor.setResolution(12);      // 12-bit = 0.0625°C resolution
  Serial.println(F("Sensors initialised."));
}

// ── Read average ADC (removes noise) ─────────────────────────
float read_adc_avg(uint8_t pin) {
  long sum = 0;
  for (int i = 0; i < ADC_SAMPLES; i++) {
    sum += analogRead(pin);
    delay(5);
  }
  return (float)(sum / ADC_SAMPLES);
}

// ── Convert ADC raw value → voltage ──────────────────────────
float adc_to_voltage(float raw) {
  return (raw / ADC_RESOLUTION) * ADC_VREF;
}

// ────────────────────────────────────────────────────────────
//  pH SENSOR (SEN0161 or analog pH probe)
//
//  pH probe outputs 0–5V (use voltage divider: 10kΩ + 20kΩ to get 0–3.3V)
//  Calibration: measure voltage in pH 4 and pH 7 buffers
//  slope     = (pH2 - pH1) / (V2 - V1)
//  intercept = pH1 - slope * V1
// ────────────────────────────────────────────────────────────
float read_ph() {
  float raw     = read_adc_avg(PIN_PH);
  float voltage = adc_to_voltage(raw);

  // If using voltage divider (5V sensor → 3.3V ADC):
  // voltage = voltage * (30.0f / 20.0f);  // scale back to 5V range

  float ph = ph_slope * voltage + ph_intercept;
  ph = constrain(ph, 0.0f, 14.0f);

  Serial.printf("  [pH]  raw=%.0f  V=%.3f  pH=%.2f\n", raw, voltage, ph);
  return ph;
}

// ── Calibrate pH with a reference buffer solution ────────────
void calibrate_ph(float reference_ph) {
  float raw     = read_adc_avg(PIN_PH);
  float voltage = adc_to_voltage(raw);
  // Single-point offset calibration
  ph_intercept = reference_ph - ph_slope * voltage;
  Serial.printf("pH calibrated: new intercept=%.4f at ref pH %.1f\n",
                ph_intercept, reference_ph);
}

// ────────────────────────────────────────────────────────────
//  TURBIDITY SENSOR (SEN0189 / TS-300B)
//
//  Output: Analog voltage (inversely proportional to turbidity)
//  Clear water ≈ 4.2V → 0 NTU
//  Higher turbidity → lower voltage
//  Approximate: NTU = (CLEAR_V - measured_V) * scale_factor
// ────────────────────────────────────────────────────────────
float read_turbidity() {
  float raw     = read_adc_avg(PIN_TURBIDITY);
  float voltage = adc_to_voltage(raw);

  // Scale to 5V range (if sensor powered by 5V with divider)
  // voltage = voltage * (5.0f / 3.3f);

  // Linear approximation: clear = 4.2V → 0 NTU
  float ntu = 0.0f;
  if (voltage >= TURBIDITY_CLEAR_VOLTAGE) {
    ntu = 0.0f;
  } else {
    // Map voltage drop to NTU
    float voltage_drop = TURBIDITY_CLEAR_VOLTAGE - voltage;
    ntu = (voltage_drop / TURBIDITY_CLEAR_VOLTAGE) * TURBIDITY_MAX_NTU * 2.5f;
  }

  ntu = constrain(ntu, 0.0f, TURBIDITY_MAX_NTU);
  Serial.printf("  [Turbidity]  raw=%.0f  V=%.3f  NTU=%.2f\n", raw, voltage, ntu);
  return ntu;
}

// ────────────────────────────────────────────────────────────
//  TDS SENSOR (Gravity Analog TDS — DFRobot)
//
//  Powered by 3.3V or 5V. Analog output 0–2.3V
//  Formula from DFRobot datasheet (temp-compensated):
//  compensationCoeff = 1.0 + TDS_TEMP_COEFFICIENT * (T - 25.0)
//  compensationVoltage = voltage / compensationCoeff
//  TDS = (133.42 * V³ - 255.86 * V² + 857.39 * V) * 0.5
// ────────────────────────────────────────────────────────────
float read_tds(float temperature) {
  float raw     = read_adc_avg(PIN_TDS);
  float voltage = adc_to_voltage(raw);

  // Temperature compensation
  float compensationCoeff = 1.0f + TDS_TEMP_COEFFICIENT * (temperature - 25.0f);
  float compVoltage       = voltage / compensationCoeff;

  // DFRobot polynomial formula
  float tds = (133.42f * compVoltage * compVoltage * compVoltage
             - 255.86f * compVoltage * compVoltage
             + 857.39f * compVoltage) * 0.5f * TDS_K_VALUE;

  tds = constrain(tds, 0.0f, 2000.0f);
  Serial.printf("  [TDS]  raw=%.0f  V=%.3f  TDS=%.2f mg/L\n", raw, voltage, tds);
  return tds;
}

// ────────────────────────────────────────────────────────────
//  DS18B20 TEMPERATURE SENSOR
//
//  Digital 1-Wire protocol. Very accurate ±0.5°C.
//  Requires 4.7kΩ pull-up resistor between DATA and 3.3V.
//  Takes ~750ms for 12-bit conversion.
// ────────────────────────────────────────────────────────────
float read_temperature(bool& valid) {
  tempSensor.requestTemperatures();
  // Blocking wait for 12-bit conversion (750ms)
  // For non-blocking, use requestTemperaturesByIndex with setWaitForConversion(false)
  delay(800);

  float temp = tempSensor.getTempCByIndex(0);

  if (temp == DEVICE_DISCONNECTED_C || temp < -55.0f || temp > 125.0f) {
    Serial.println(F("  [Temp]  ✘ Sensor disconnected or error!"));
    valid = false;
    return 25.0f; // Return default for TDS compensation
  }

  valid = true;
  Serial.printf("  [Temp]  %.2f °C\n", temp);
  return temp;
}

// ────────────────────────────────────────────────────────────
//  READ ALL SENSORS — main call from loop()
// ────────────────────────────────────────────────────────────
SensorData read_all_sensors() {
  SensorData data;

  // Read temperature FIRST — needed for TDS compensation
  data.temperature = read_temperature(data.temp_valid);
  data.ph          = read_ph();
  data.turbidity   = read_turbidity();
  data.tds         = read_tds(data.temperature);

  return data;
}
