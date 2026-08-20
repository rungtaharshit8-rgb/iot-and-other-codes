/*
 * wqi.h — Water Quality Index Computation
 * =========================================
 * Computes WHO-standard sub-indices for each parameter,
 * then combines them into a weighted composite WQI score.
 *
 *  WQI = (pH×0.25) + (Turbidity×0.20) + (TDS×0.20) + (Temp×0.15)
 *  Note: Dissolved Oxygen weight (0.20) is redistributed here
 *        since we have no DO sensor. Adjust if you add one.
 *
 *  Score → Status:
 *  90–100 : Excellent
 *  75–89  : Good
 *  50–74  : Fair
 *  25–49  : Poor
 *  0–24   : Dangerous
 */

#pragma once
#include <Arduino.h>
#include "sensors.h"

// ── WQI Result Structure ─────────────────────────────────────
struct WQIResult {
  int   score;          // 0–100
  char  status[16];     // "Excellent" etc.
  float ph_si;          // pH sub-index
  float turbidity_si;   // turbidity sub-index
  float tds_si;         // TDS sub-index
  float temp_si;        // temperature sub-index
};

// ── Weights (must sum to 1.0) ─────────────────────────────────
#define W_PH          0.30f
#define W_TURBIDITY   0.25f
#define W_TDS         0.25f
#define W_TEMP        0.20f

// ────────────────────────────────────────────────────────────
//  SUB-INDEX FUNCTIONS
//  Each returns 0.0 (worst) – 100.0 (ideal)
// ────────────────────────────────────────────────────────────

// pH sub-index
// Ideal pH = 7.0  |  WHO safe range: 6.5–8.5
// Penalty increases linearly away from 7.0
float ph_subindex(float ph) {
  const float ideal  = 7.0f;
  const float maxDev = 7.0f;  // max possible deviation from 7 (pH 0 or 14)
  float deviation    = fabsf(ph - ideal);
  float si           = 100.0f - (deviation / maxDev) * 100.0f;
  return constrain(si, 0.0f, 100.0f);
}

// Turbidity sub-index
// WHO limit: 5 NTU for drinking water
// >5 NTU: penalty, >50 NTU: score = 0
float turbidity_subindex(float ntu) {
  if (ntu <= 1.0f)  return 100.0f;
  if (ntu >= 50.0f) return 0.0f;
  // Log-based penalty for realistic scoring
  float si = 100.0f - (ntu / 50.0f) * 100.0f;
  return constrain(si, 0.0f, 100.0f);
}

// TDS sub-index
// WHO guideline: <300 mg/L good, <600 acceptable, >1000 poor
float tds_subindex(float tds) {
  if (tds <= 50.0f)   return 100.0f;
  if (tds >= 1000.0f) return 0.0f;
  float si = 100.0f - ((tds - 50.0f) / 950.0f) * 100.0f;
  return constrain(si, 0.0f, 100.0f);
}

// Temperature sub-index
// Ideal: 20°C  |  Acceptable: 10–30°C
// >35°C or <5°C = 0
float temp_subindex(float temp) {
  const float ideal = 20.0f;
  if (temp < 5.0f || temp > 45.0f) return 0.0f;
  float deviation = fabsf(temp - ideal);
  float si        = 100.0f - (deviation / 25.0f) * 100.0f;
  return constrain(si, 0.0f, 100.0f);
}

// ── Map WQI score to status label ────────────────────────────
void wqi_to_status(int score, char* buf) {
  if      (score >= 90) strcpy(buf, "Excellent");
  else if (score >= 75) strcpy(buf, "Good");
  else if (score >= 50) strcpy(buf, "Fair");
  else if (score >= 25) strcpy(buf, "Poor");
  else                  strcpy(buf, "Dangerous");
}

// ── Compute composite WQI ────────────────────────────────────
WQIResult compute_wqi(const SensorData& d) {
  WQIResult r;

  r.ph_si          = ph_subindex(d.ph);
  r.turbidity_si   = turbidity_subindex(d.turbidity);
  r.tds_si         = tds_subindex(d.tds);
  r.temp_si        = temp_subindex(d.temperature);

  float wqi = (r.ph_si        * W_PH)
            + (r.turbidity_si * W_TURBIDITY)
            + (r.tds_si       * W_TDS)
            + (r.temp_si      * W_TEMP);

  r.score = (int)roundf(wqi);
  r.score = constrain(r.score, 0, 100);
  wqi_to_status(r.score, r.status);

  return r;
}
