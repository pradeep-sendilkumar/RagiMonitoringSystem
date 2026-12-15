/*
  Deterministic status + fan logic — mirrors the ESP32 firmware so the
  dashboard and the device agree. Thresholds are placeholders to validate.
*/

const DEFAULT_THRESHOLDS = {
  humWarn: 60,    // %RH
  humDanger: 70,
  tempWarn: 35,   // C
  tempDanger: 40,
};

const RANK = { SAFE: 0, WARNING: 1, DANGER: 2 };

function levelFromHum(h, t) {
  if (h >= t.humDanger) return 'DANGER';
  if (h >= t.humWarn) return 'WARNING';
  return 'SAFE';
}
function levelFromTemp(temp, t) {
  if (temp >= t.tempDanger) return 'DANGER';
  if (temp >= t.tempWarn) return 'WARNING';
  return 'SAFE';
}
function worst(a, b) {
  return RANK[a] >= RANK[b] ? a : b;
}

function computeStatus(humidity, tempC, thresholds) {
  return worst(levelFromHum(humidity, thresholds), levelFromTemp(tempC, thresholds));
}

// Fan hysteresis: ON at/above humDanger, OFF below humWarn, else keep previous.
function computeFan(humidity, prevFan, thresholds) {
  if (humidity >= thresholds.humDanger) return true;
  if (humidity < thresholds.humWarn) return false;
  return prevFan;
}

module.exports = { DEFAULT_THRESHOLDS, computeStatus, computeFan };
