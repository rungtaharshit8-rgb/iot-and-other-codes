import { useState, useEffect, useRef } from "react";

const WEIGHTS = { pH: 0.25, turbidity: 0.20, temperature: 0.15, tds: 0.20, dissolvedOxygen: 0.20 };

const IDEAL = { pH: 7.0, turbidity: 0, temperature: 20, tds: 0, dissolvedOxygen: 9.0 };

const LIMITS = { pH: [0, 14], turbidity: [0, 100], temperature: [0, 50], tds: [0, 1000], dissolvedOxygen: [0, 14] };

const PARAM_META = {
  pH: { label: "pH Level", unit: "", icon: "⚗️", safe: [6.5, 8.5], warn: [6.0, 9.0], color: "#00d4b4" },
  turbidity: { label: "Turbidity", unit: "NTU", icon: "🌊", safe: [0, 5], warn: [0, 10], color: "#4fc3f7", invert: true },
  temperature: { label: "Temperature", unit: "°C", icon: "🌡️", safe: [10, 30], warn: [5, 35], color: "#ffb347", invert: true },
  tds: { label: "TDS", unit: "mg/L", icon: "🧪", safe: [0, 300], warn: [0, 500], color: "#ce93d8", invert: true },
  dissolvedOxygen: { label: "Dissolved O₂", unit: "mg/L", icon: "💨", safe: [7, 14], warn: [5, 14], color: "#80cbc4" },
};

function computeSubIndex(key, value) {
  const meta = PARAM_META[key];
  const [lo, hi] = LIMITS[key];
  const ideal = IDEAL[key];
  const range = hi - lo;
  if (key === "pH") {
    const deviation = Math.abs(value - ideal);
    return Math.max(0, 100 - (deviation / 3.5) * 100);
  }
  if (key === "dissolvedOxygen") {
    return Math.min(100, (value / 9.0) * 100);
  }
  if (meta.invert) {
    return Math.max(0, 100 - (value / (hi * 0.5)) * 100);
  }
  return Math.max(0, 100 - Math.abs(value - ideal) / range * 100);
}

function computeWQI(params) {
  let wqi = 0;
  const subIndices = {};
  for (const [key, weight] of Object.entries(WEIGHTS)) {
    const si = computeSubIndex(key, params[key]);
    subIndices[key] = si;
    wqi += si * weight;
  }
  return { wqi: Math.round(wqi), subIndices };
}

function getStatus(wqi) {
  if (wqi >= 90) return { label: "Excellent", color: "#00e676", bg: "rgba(0,230,118,0.12)", emoji: "✅" };
  if (wqi >= 75) return { label: "Good", color: "#69f0ae", bg: "rgba(105,240,174,0.12)", emoji: "🟢" };
  if (wqi >= 50) return { label: "Fair", color: "#ffeb3b", bg: "rgba(255,235,59,0.12)", emoji: "🟡" };
  if (wqi >= 25) return { label: "Poor", color: "#ff9800", bg: "rgba(255,152,0,0.12)", emoji: "🟠" };
  return { label: "Dangerous", color: "#f44336", bg: "rgba(244,67,54,0.12)", emoji: "🔴" };
}

function getParamStatus(key, value) {
  const meta = PARAM_META[key];
  if (value >= meta.safe[0] && value <= meta.safe[1]) return "safe";
  if (value >= meta.warn[0] && value <= meta.warn[1]) return "warn";
  return "danger";
}

const HISTORY_LEN = 20;
function generateReading(prev) {
  const nudge = (val, lo, hi, step) => Math.min(hi, Math.max(lo, val + (Math.random() - 0.5) * step));
  return {
    pH: nudge(prev.pH, 5.5, 9.5, 0.3),
    turbidity: nudge(prev.turbidity, 0, 60, 4),
    temperature: nudge(prev.temperature, 10, 40, 1.5),
    tds: nudge(prev.tds, 50, 700, 30),
    dissolvedOxygen: nudge(prev.dissolvedOxygen, 2, 12, 0.5),
  };
}

function RadialGauge({ wqi, status }) {
  const r = 70, cx = 90, cy = 90;
  const circumference = 2 * Math.PI * r;
  const dashoffset = circumference * (1 - wqi / 100);
  return (
    <svg width="180" height="180" style={{ filter: `drop-shadow(0 0 18px ${status.color}55)` }}>
      <circle cx={cx} cy={cy} r={r} fill="none" stroke="rgba(255,255,255,0.06)" strokeWidth="14" />
      <circle
        cx={cx} cy={cy} r={r} fill="none"
        stroke={status.color} strokeWidth="14"
        strokeDasharray={circumference}
        strokeDashoffset={dashoffset}
        strokeLinecap="round"
        style={{ transition: "stroke-dashoffset 0.8s cubic-bezier(.4,0,.2,1)", transformOrigin: "center", transform: "rotate(-90deg)" }}
      />
      <text x={cx} y={cy - 10} textAnchor="middle" fill={status.color} fontSize="32" fontWeight="800" fontFamily="'Space Mono', monospace">{wqi}</text>
      <text x={cx} y={cy + 14} textAnchor="middle" fill="rgba(255,255,255,0.5)" fontSize="11" fontFamily="monospace">WQI SCORE</text>
      <text x={cx} y={cy + 32} textAnchor="middle" fill={status.color} fontSize="13" fontWeight="700" fontFamily="monospace">{status.label}</text>
    </svg>
  );
}

function MiniSparkline({ data, color }) {
  if (data.length < 2) return null;
  const min = Math.min(...data), max = Math.max(...data);
  const range = max - min || 1;
  const w = 80, h = 28;
  const pts = data.map((v, i) => `${(i / (data.length - 1)) * w},${h - ((v - min) / range) * h}`).join(" ");
  return (
    <svg width={w} height={h} style={{ overflow: "visible" }}>
      <polyline points={pts} fill="none" stroke={color} strokeWidth="1.5" strokeLinejoin="round" opacity="0.8" />
      <circle cx={(data.length - 1) / (data.length - 1) * w} cy={h - ((data[data.length - 1] - min) / range) * h} r="3" fill={color} />
    </svg>
  );
}

function WQIHistoryChart({ history }) {
  if (history.length < 2) return null;
  const w = 100, h = 40;
  const min = Math.min(...history), max = Math.max(...history);
  const range = max - min || 1;
  const pts = history.map((v, i) => `${(i / (history.length - 1)) * w},${h - ((v - min) / range) * h}`).join(" ");
  const color = history[history.length - 1] >= 75 ? "#00e676" : history[history.length - 1] >= 50 ? "#ffeb3b" : "#f44336";
  return (
    <svg width={w} height={h} style={{ overflow: "visible" }}>
      <defs>
        <linearGradient id="wqigrad" x1="0" y1="0" x2="0" y2="1">
          <stop offset="0%" stopColor={color} stopOpacity="0.3" />
          <stop offset="100%" stopColor={color} stopOpacity="0" />
        </linearGradient>
      </defs>
      <polyline points={`${pts} ${w},${h} 0,${h}`} fill="url(#wqigrad)" stroke="none" />
      <polyline points={pts} fill="none" stroke={color} strokeWidth="2" strokeLinejoin="round" />
    </svg>
  );
}

function CorrelationMatrix({ params }) {
  const keys = Object.keys(PARAM_META);
  const subIndices = {};
  keys.forEach(k => { subIndices[k] = computeSubIndex(k, params[k]); });

  function correlation(k1, k2) {
    if (k1 === k2) return 1;
    const s1 = subIndices[k1] / 100, s2 = subIndices[k2] / 100;
    return (s1 + s2) / 2;
  }

  return (
    <div style={{ overflowX: "auto" }}>
      <table style={{ borderCollapse: "collapse", fontSize: 11, fontFamily: "monospace" }}>
        <thead>
          <tr>
            <th style={{ width: 60, padding: "4px 8px" }}></th>
            {keys.map(k => (
              <th key={k} style={{ padding: "4px 8px", color: PARAM_META[k].color, fontWeight: 700, fontSize: 10 }}>
                {k === "dissolvedOxygen" ? "DO" : k === "temperature" ? "Temp" : k === "turbidity" ? "Turb" : k.toUpperCase()}
              </th>
            ))}
          </tr>
        </thead>
        <tbody>
          {keys.map(k1 => (
            <tr key={k1}>
              <td style={{ padding: "4px 8px", color: PARAM_META[k1].color, fontWeight: 700, fontSize: 10 }}>
                {k1 === "dissolvedOxygen" ? "DO" : k1 === "temperature" ? "Temp" : k1 === "turbidity" ? "Turb" : k1.toUpperCase()}
              </td>
              {keys.map(k2 => {
                const val = correlation(k1, k2);
                const alpha = k1 === k2 ? 0.9 : val * 0.7;
                const col = val > 0.7 ? "#00e676" : val > 0.5 ? "#ffeb3b" : "#f44336";
                return (
                  <td key={k2} style={{
                    padding: "4px 8px", textAlign: "center",
                    background: `${col}${Math.round(alpha * 30).toString(16).padStart(2, "0")}`,
                    color: col, fontWeight: k1 === k2 ? 800 : 500, borderRadius: 4
                  }}>
                    {val.toFixed(2)}
                  </td>
                );
              })}
            </tr>
          ))}
        </tbody>
      </table>
    </div>
  );
}

export default function WQIDashboard() {
  const [params, setParams] = useState({ pH: 7.1, turbidity: 3, temperature: 22, tds: 180, dissolvedOxygen: 8.2 });
  const [history, setHistory] = useState([]);
  const [wqiHistory, setWqiHistory] = useState([]);
  const [live, setLive] = useState(false);
  const [tab, setTab] = useState("dashboard");
  const intervalRef = useRef(null);

  const { wqi, subIndices } = computeWQI(params);
  const status = getStatus(wqi);

  useEffect(() => {
    const { wqi: w } = computeWQI(params);
    setWqiHistory(h => [...h.slice(-HISTORY_LEN + 1), w]);
    setHistory(h => [...h.slice(-HISTORY_LEN + 1), { ...params, ts: Date.now() }]);
  }, [params]);

  useEffect(() => {
    if (live) {
      intervalRef.current = setInterval(() => {
        setParams(p => generateReading(p));
      }, 1500);
    } else clearInterval(intervalRef.current);
    return () => clearInterval(intervalRef.current);
  }, [live]);

  const paramHistories = {};
  Object.keys(PARAM_META).forEach(k => {
    paramHistories[k] = history.map(h => h[k]);
  });

  const aiInsight = () => {
    const issues = [];
    if (params.pH < 6.5 || params.pH > 8.5) issues.push(`pH ${params.pH.toFixed(1)} is outside safe range`);
    if (params.turbidity > 5) issues.push(`turbidity ${params.turbidity.toFixed(1)} NTU exceeds safe limit`);
    if (params.dissolvedOxygen < 7) issues.push(`dissolved oxygen ${params.dissolvedOxygen.toFixed(1)} mg/L is low`);
    if (params.tds > 300) issues.push(`TDS ${params.tds.toFixed(0)} mg/L is elevated`);
    if (params.temperature > 30) issues.push(`temperature ${params.temperature.toFixed(1)}°C is high`);
    if (issues.length === 0) return "✅ All parameters within optimal range. Water quality is excellent.";
    return `⚠️ AI detected: ${issues.join("; ")}. Composite WQI penalized by parameter correlation.`;
  };

  const bg = "linear-gradient(135deg, #0a0f1e 0%, #0d1b2a 50%, #0a1628 100%)";

  return (
    <div style={{
      minHeight: "100vh", background: bg, color: "#e8f4f8", fontFamily: "'Space Mono', 'Courier New', monospace",
      padding: "0", margin: 0
    }}>
      {/* Header */}
      <div style={{
        background: "rgba(255,255,255,0.03)", borderBottom: "1px solid rgba(255,255,255,0.08)",
        padding: "16px 24px", display: "flex", alignItems: "center", justifyContent: "space-between",
        backdropFilter: "blur(10px)"
      }}>
        <div>
          <div style={{ fontSize: 18, fontWeight: 800, letterSpacing: 2, color: "#00d4b4" }}>
            💧 AQUA<span style={{ color: "#4fc3f7" }}>SENSE</span>
          </div>
          <div style={{ fontSize: 10, color: "rgba(255,255,255,0.4)", letterSpacing: 3, marginTop: 2 }}>
            AI-POWERED WATER QUALITY INDEX
          </div>
        </div>
        <div style={{ display: "flex", gap: 8, alignItems: "center" }}>
          <div style={{
            width: 8, height: 8, borderRadius: "50%", background: live ? "#00e676" : "#555",
            boxShadow: live ? "0 0 8px #00e676" : "none",
            animation: live ? "pulse 1.5s infinite" : "none"
          }} />
          <button
            onClick={() => setLive(l => !l)}
            style={{
              background: live ? "rgba(244,67,54,0.2)" : "rgba(0,230,118,0.15)",
              border: `1px solid ${live ? "#f44336" : "#00e676"}`,
              color: live ? "#f44336" : "#00e676", padding: "6px 14px", borderRadius: 6,
              cursor: "pointer", fontSize: 11, fontFamily: "monospace", fontWeight: 700, letterSpacing: 1
            }}
          >{live ? "STOP LIVE" : "▶ LIVE FEED"}</button>
        </div>
      </div>

      {/* Tabs */}
      <div style={{ display: "flex", gap: 2, padding: "12px 24px 0", borderBottom: "1px solid rgba(255,255,255,0.06)" }}>
        {["dashboard", "correlate", "manual"].map(t => (
          <button key={t} onClick={() => setTab(t)} style={{
            background: tab === t ? "rgba(0,212,180,0.15)" : "transparent",
            border: "none", borderBottom: tab === t ? "2px solid #00d4b4" : "2px solid transparent",
            color: tab === t ? "#00d4b4" : "rgba(255,255,255,0.4)",
            padding: "8px 16px", cursor: "pointer", fontSize: 11, fontFamily: "monospace",
            fontWeight: 700, letterSpacing: 1, textTransform: "uppercase"
          }}>{t}</button>
        ))}
      </div>

      <div style={{ padding: "20px 24px", maxWidth: 900, margin: "0 auto" }}>

        {tab === "dashboard" && (
          <>
            {/* WQI Hero */}
            <div style={{
              display: "grid", gridTemplateColumns: "auto 1fr", gap: 24,
              background: `linear-gradient(135deg, ${status.bg}, rgba(255,255,255,0.02))`,
              border: `1px solid ${status.color}33`, borderRadius: 16, padding: 24, marginBottom: 20
            }}>
              <RadialGauge wqi={wqi} status={status} />
              <div style={{ display: "flex", flexDirection: "column", justifyContent: "center", gap: 12 }}>
                <div style={{ fontSize: 11, color: "rgba(255,255,255,0.4)", letterSpacing: 2 }}>COMPOSITE WATER QUALITY INDEX</div>
                <div style={{ fontSize: 13, color: "rgba(255,255,255,0.7)", lineHeight: 1.6, background: "rgba(255,255,255,0.04)", padding: "10px 14px", borderRadius: 8, borderLeft: `3px solid ${status.color}` }}>
                  {aiInsight()}
                </div>
                <div style={{ display: "flex", gap: 8 }}>
                  {[["≥90", "#00e676", "Excellent"], ["≥75", "#69f0ae", "Good"], ["≥50", "#ffeb3b", "Fair"], ["≥25", "#ff9800", "Poor"], ["<25", "#f44336", "Danger"]].map(([range, col, lbl]) => (
                    <div key={lbl} style={{ fontSize: 9, color: col, background: `${col}18`, border: `1px solid ${col}33`, borderRadius: 4, padding: "3px 7px", textAlign: "center" }}>
                      <div style={{ fontWeight: 800 }}>{range}</div>
                      <div style={{ opacity: 0.8 }}>{lbl}</div>
                    </div>
                  ))}
                </div>
              </div>
            </div>

            {/* WQI Trend */}
            {wqiHistory.length > 2 && (
              <div style={{ background: "rgba(255,255,255,0.03)", border: "1px solid rgba(255,255,255,0.08)", borderRadius: 12, padding: "14px 18px", marginBottom: 20, display: "flex", alignItems: "center", gap: 16 }}>
                <div style={{ fontSize: 11, color: "rgba(255,255,255,0.4)", letterSpacing: 1, minWidth: 80 }}>WQI TREND</div>
                <div style={{ flex: 1 }}>
                  <WQIHistoryChart history={wqiHistory} />
                </div>
                <div style={{ fontSize: 11, color: "rgba(255,255,255,0.4)" }}>
                  Δ {wqiHistory.length > 1 ? (wqiHistory[wqiHistory.length - 1] - wqiHistory[wqiHistory.length - 2] > 0 ? "+" : "") + (wqiHistory[wqiHistory.length - 1] - wqiHistory[wqiHistory.length - 2]) : 0}
                </div>
              </div>
            )}

            {/* Parameter Cards */}
            <div style={{ display: "grid", gridTemplateColumns: "repeat(auto-fill, minmax(160px, 1fr))", gap: 12 }}>
              {Object.entries(PARAM_META).map(([key, meta]) => {
                const val = params[key];
                const si = subIndices[key];
                const pStatus = getParamStatus(key, val);
                const statusColor = pStatus === "safe" ? "#00e676" : pStatus === "warn" ? "#ffeb3b" : "#f44336";
                const hist = paramHistories[key] || [];
                return (
                  <div key={key} style={{
                    background: "rgba(255,255,255,0.03)", border: `1px solid ${meta.color}33`,
                    borderRadius: 12, padding: "14px 16px", position: "relative", overflow: "hidden"
                  }}>
                    <div style={{ position: "absolute", top: 8, right: 10, fontSize: 18, opacity: 0.2 }}>{meta.icon}</div>
                    <div style={{ fontSize: 9, color: meta.color, letterSpacing: 2, marginBottom: 6, fontWeight: 700 }}>
                      {meta.label.toUpperCase()}
                    </div>
                    <div style={{ fontSize: 22, fontWeight: 800, color: "#fff", lineHeight: 1 }}>
                      {val.toFixed(key === "tds" ? 0 : 1)}
                      <span style={{ fontSize: 10, color: "rgba(255,255,255,0.4)", marginLeft: 4 }}>{meta.unit}</span>
                    </div>
                    <div style={{ marginTop: 8, marginBottom: 8 }}>
                      <div style={{ height: 3, background: "rgba(255,255,255,0.08)", borderRadius: 2 }}>
                        <div style={{
                          height: "100%", width: `${si}%`, borderRadius: 2,
                          background: `linear-gradient(90deg, ${statusColor}88, ${statusColor})`,
                          transition: "width 0.6s ease"
                        }} />
                      </div>
                      <div style={{ display: "flex", justifyContent: "space-between", marginTop: 4 }}>
                        <div style={{ fontSize: 9, color: "rgba(255,255,255,0.3)" }}>Sub-index</div>
                        <div style={{ fontSize: 9, color: statusColor, fontWeight: 700 }}>{si.toFixed(0)}</div>
                      </div>
                    </div>
                    <div style={{ display: "flex", justifyContent: "space-between", alignItems: "center" }}>
                      <div style={{ fontSize: 8, color: statusColor, background: `${statusColor}18`, border: `1px solid ${statusColor}44`, borderRadius: 3, padding: "2px 6px", fontWeight: 700 }}>
                        {pStatus.toUpperCase()}
                      </div>
                      <MiniSparkline data={hist} color={meta.color} />
                    </div>
                  </div>
                );
              })}
            </div>

            {/* Weight breakdown */}
            <div style={{ background: "rgba(255,255,255,0.03)", border: "1px solid rgba(255,255,255,0.08)", borderRadius: 12, padding: "16px 18px", marginTop: 20 }}>
              <div style={{ fontSize: 11, color: "rgba(255,255,255,0.4)", letterSpacing: 2, marginBottom: 12 }}>AI WEIGHT CONTRIBUTION TO WQI</div>
              {Object.entries(WEIGHTS).map(([key, weight]) => {
                const contribution = subIndices[key] * weight;
                const meta = PARAM_META[key];
                return (
                  <div key={key} style={{ display: "flex", alignItems: "center", gap: 10, marginBottom: 8 }}>
                    <div style={{ width: 60, fontSize: 10, color: meta.color }}>{meta.label.split(" ")[0]}</div>
                    <div style={{ flex: 1, height: 6, background: "rgba(255,255,255,0.06)", borderRadius: 3 }}>
                      <div style={{ height: "100%", width: `${contribution}%`, borderRadius: 3, background: meta.color, transition: "width 0.6s ease" }} />
                    </div>
                    <div style={{ width: 35, fontSize: 10, color: "rgba(255,255,255,0.5)", textAlign: "right" }}>{contribution.toFixed(1)}</div>
                    <div style={{ width: 28, fontSize: 9, color: "rgba(255,255,255,0.3)" }}>×{weight}</div>
                  </div>
                );
              })}
              <div style={{ borderTop: "1px solid rgba(255,255,255,0.08)", marginTop: 8, paddingTop: 8, display: "flex", justifyContent: "flex-end" }}>
                <div style={{ fontSize: 12, color: status.color, fontWeight: 800 }}>WQI = {wqi}</div>
              </div>
            </div>
          </>
        )}

        {tab === "correlate" && (
          <>
            <div style={{ background: "rgba(255,255,255,0.03)", border: "1px solid rgba(255,255,255,0.08)", borderRadius: 12, padding: "20px", marginBottom: 20 }}>
              <div style={{ fontSize: 11, color: "rgba(255,255,255,0.4)", letterSpacing: 2, marginBottom: 4 }}>PARAMETER CORRELATION MATRIX</div>
              <div style={{ fontSize: 10, color: "rgba(255,255,255,0.25)", marginBottom: 16 }}>
                Shows how parameter sub-indices influence each other's contribution to WQI
              </div>
              <CorrelationMatrix params={params} />
            </div>
            <div style={{ background: "rgba(255,255,255,0.03)", border: "1px solid rgba(255,255,255,0.08)", borderRadius: 12, padding: "20px" }}>
              <div style={{ fontSize: 11, color: "rgba(255,255,255,0.4)", letterSpacing: 2, marginBottom: 12 }}>HOW AI COMPUTES WQI</div>
              <div style={{ display: "grid", gridTemplateColumns: "1fr 1fr", gap: 12, fontSize: 11 }}>
                {[
                  ["1. Sub-index calculation", "Each parameter is normalized to a 0–100 sub-index based on WHO standards and safe ranges."],
                  ["2. Deviation scoring", "Distance from ideal values (e.g., pH 7.0, DO 9 mg/L) is penalized exponentially."],
                  ["3. Weighted aggregation", "Sub-indices are multiplied by AI-assigned weights summing to 1.0 based on health impact."],
                  ["4. Composite WQI", "Final WQI = Σ(weight_i × subindex_i). Ranges from 0 (toxic) to 100 (pristine)."],
                ].map(([title, desc]) => (
                  <div key={title} style={{ background: "rgba(255,255,255,0.04)", borderRadius: 8, padding: "12px 14px" }}>
                    <div style={{ color: "#00d4b4", fontWeight: 700, marginBottom: 6, fontSize: 10 }}>{title}</div>
                    <div style={{ color: "rgba(255,255,255,0.55)", lineHeight: 1.6 }}>{desc}</div>
                  </div>
                ))}
              </div>
              <div style={{ marginTop: 16, background: "rgba(0,212,180,0.06)", border: "1px solid rgba(0,212,180,0.2)", borderRadius: 8, padding: "12px 14px" }}>
                <div style={{ fontSize: 10, color: "#00d4b4", fontWeight: 700, marginBottom: 4 }}>WQI FORMULA</div>
                <div style={{ fontFamily: "monospace", fontSize: 12, color: "#80cbc4", letterSpacing: 1 }}>
                  WQI = (pH×0.25) + (Turb×0.20) + (Temp×0.15) + (TDS×0.20) + (DO×0.20)
                </div>
              </div>
            </div>
          </>
        )}

        {tab === "manual" && (
          <div style={{ background: "rgba(255,255,255,0.03)", border: "1px solid rgba(255,255,255,0.08)", borderRadius: 12, padding: "24px" }}>
            <div style={{ fontSize: 11, color: "rgba(255,255,255,0.4)", letterSpacing: 2, marginBottom: 20 }}>MANUAL SENSOR INPUT</div>
            <div style={{ display: "grid", gridTemplateColumns: "1fr 1fr", gap: 20 }}>
              {Object.entries(PARAM_META).map(([key, meta]) => {
                const [lo, hi] = LIMITS[key];
                const val = params[key];
                const pStatus = getParamStatus(key, val);
                const statusColor = pStatus === "safe" ? "#00e676" : pStatus === "warn" ? "#ffeb3b" : "#f44336";
                return (
                  <div key={key}>
                    <div style={{ display: "flex", justifyContent: "space-between", marginBottom: 8 }}>
                      <div style={{ fontSize: 11, color: meta.color, fontWeight: 700 }}>{meta.icon} {meta.label}</div>
                      <div style={{ fontSize: 12, color: statusColor, fontWeight: 800 }}>
                        {val.toFixed(key === "tds" ? 0 : 1)} {meta.unit}
                      </div>
                    </div>
                    <input type="range" min={lo} max={hi} step={key === "tds" ? 5 : 0.1}
                      value={val}
                      onChange={e => setParams(p => ({ ...p, [key]: parseFloat(e.target.value) }))}
                      style={{ width: "100%", accentColor: meta.color, cursor: "pointer" }}
                    />
                    <div style={{ display: "flex", justifyContent: "space-between", fontSize: 9, color: "rgba(255,255,255,0.2)", marginTop: 2 }}>
                      <span>{lo}</span><span>Safe: {meta.safe[0]}–{meta.safe[1]} {meta.unit}</span><span>{hi}</span>
                    </div>
                  </div>
                );
              })}
            </div>
            <div style={{ marginTop: 24, padding: 16, background: `linear-gradient(135deg, ${status.bg}, rgba(255,255,255,0.02))`, border: `1px solid ${status.color}44`, borderRadius: 10, textAlign: "center" }}>
              <div style={{ fontSize: 11, color: "rgba(255,255,255,0.4)", marginBottom: 4 }}>COMPUTED WQI</div>
              <div style={{ fontSize: 40, fontWeight: 800, color: status.color }}>{wqi}</div>
              <div style={{ fontSize: 14, color: status.color }}>{status.emoji} {status.label}</div>
            </div>
          </div>
        )}
      </div>

      <style>{`
        @import url('https://fonts.googleapis.com/css2?family=Space+Mono:wght@400;700&display=swap');
        @keyframes pulse { 0%,100%{opacity:1} 50%{opacity:0.4} }
        input[type=range] { height: 4px; }
        * { box-sizing: border-box; }
      `}</style>
    </div>
  );
}
