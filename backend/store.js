/*
  Simple in-memory store with JSON-file persistence (no native deps).
  Holds readings, alerts, per-device last-seen, and editable thresholds.
  Can be swapped for SQLite later without changing the API.
*/

const fs = require('fs');
const path = require('path');
const { DEFAULT_THRESHOLDS, computeStatus, computeFan } = require('./status');

const DATA_DIR = path.join(__dirname, 'data');
const DATA_FILE = path.join(DATA_DIR, 'store.json');
const MAX_READINGS = 2000;
const MAX_ALERTS = 500;
const STALE_MS = 15000; // device considered stale if silent this long

let state = {
  readings: [],
  alerts: [],
  config: { ...DEFAULT_THRESHOLDS },
  devices: {},
  nextId: 1,
  nextAlertId: 1,
};

(function load() {
  try {
    if (fs.existsSync(DATA_FILE)) {
      const raw = JSON.parse(fs.readFileSync(DATA_FILE, 'utf8'));
      state = Object.assign(state, raw);
      state.config = Object.assign({ ...DEFAULT_THRESHOLDS }, state.config || {});
    }
  } catch (e) {
    console.error('store load failed:', e.message);
  }
})();

let saveTimer = null;
function save() {
  if (saveTimer) return; // debounce
  saveTimer = setTimeout(() => {
    saveTimer = null;
    try {
      if (!fs.existsSync(DATA_DIR)) fs.mkdirSync(DATA_DIR, { recursive: true });
      fs.writeFileSync(DATA_FILE, JSON.stringify(state));
    } catch (e) {
      console.error('store save failed:', e.message);
    }
  }, 500);
}

function lastReadingFor(deviceId) {
  for (let i = state.readings.length - 1; i >= 0; i--) {
    if (state.readings[i].deviceId === deviceId) return state.readings[i];
  }
  return null;
}

function addReading({ deviceId, name, tempC, humidity, moisture = null, status, fanOn }) {
  const cfg = state.config;
  const prev = lastReadingFor(deviceId);
  const st = status || computeStatus(humidity, tempC, cfg);
  const prevFan = prev ? !!prev.fanOn : false;
  const fan = (fanOn === undefined || fanOn === null) ? computeFan(humidity, prevFan, cfg) : !!fanOn;
  const ts = Date.now();

  const reading = { id: state.nextId++, deviceId, ts, tempC, humidity, moisture, status: st, fanOn: fan };
  state.readings.push(reading);
  if (state.readings.length > MAX_READINGS) {
    state.readings.splice(0, state.readings.length - MAX_READINGS);
  }

  const existing = state.devices[deviceId];
  state.devices[deviceId] = {
    deviceId,
    name: name || (existing && existing.name) || deviceId,
    lastSeen: ts,
  };

  // Raise an alert when status worsens into WARNING/DANGER
  const prevStatus = prev ? prev.status : 'SAFE';
  if (st !== 'SAFE' && st !== prevStatus) {
    state.alerts.push({
      id: state.nextAlertId++,
      deviceId,
      ts,
      level: st,
      message: `${st} — humidity ${humidity}%, temp ${tempC}°C`,
    });
    if (state.alerts.length > MAX_ALERTS) {
      state.alerts.splice(0, state.alerts.length - MAX_ALERTS);
    }
  }

  save();
  return reading;
}

function getReadings({ limit = 200, deviceId } = {}) {
  let r = state.readings;
  if (deviceId) r = r.filter((x) => x.deviceId === deviceId);
  return r.slice(-limit);
}

function getLatest(deviceId) {
  if (deviceId) return lastReadingFor(deviceId);
  return state.readings.length ? state.readings[state.readings.length - 1] : null;
}

function getAlerts(limit = 50) {
  return state.alerts.slice(-limit).reverse();
}

function getConfig() {
  return { ...state.config };
}

function setConfig(patch) {
  const allowed = ['humWarn', 'humDanger', 'tempWarn', 'tempDanger'];
  const next = { ...state.config };
  for (const k of allowed) {
    if (patch[k] !== undefined) {
      const v = Number(patch[k]);
      if (!Number.isFinite(v)) throw new Error(`${k} must be a number`);
      next[k] = v;
    }
  }
  if (next.humWarn >= next.humDanger) throw new Error('humWarn must be less than humDanger');
  if (next.tempWarn >= next.tempDanger) throw new Error('tempWarn must be less than tempDanger');
  state.config = next;
  save();
  return { ...state.config };
}

function getDevices() {
  const now = Date.now();
  return Object.values(state.devices).map((d) => ({ ...d, stale: now - d.lastSeen > STALE_MS }));
}

module.exports = { addReading, getReadings, getLatest, getAlerts, getConfig, setConfig, getDevices };
