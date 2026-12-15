/*
  Ragi Monitor backend: REST API + serves the dashboard.
  Run:  npm install  then  npm start   (default http://localhost:3000)
*/

const express = require('express');
const path = require('path');
const store = require('./store');

const app = express();
const PORT = process.env.PORT || 3000;
const DEVICE_KEY = process.env.DEVICE_KEY || null; // optional shared key for POSTs

app.use(express.json());
app.use(express.static(path.join(__dirname, 'public')));

app.get('/api/health', (req, res) => res.json({ ok: true, time: Date.now() }));

// Ingest a reading from a device (or the simulator)
app.post('/api/readings', (req, res) => {
  if (DEVICE_KEY && req.get('x-device-key') !== DEVICE_KEY) {
    return res.status(401).json({ error: 'bad or missing device key' });
  }
  const { deviceId, tempC, humidity, moisture, status, fanOn, name } = req.body || {};
  const h = Number(humidity);
  const t = Number(tempC);

  if (!deviceId || typeof deviceId !== 'string') {
    return res.status(400).json({ error: 'deviceId (string) is required' });
  }
  if (!Number.isFinite(h) || h < 0 || h > 100) {
    return res.status(400).json({ error: 'humidity must be a number 0-100' });
  }
  if (!Number.isFinite(t) || t < -40 || t > 125) {
    return res.status(400).json({ error: 'tempC must be a number -40..125' });
  }
  const m = moisture === undefined || moisture === null ? null : Number(moisture);

  const reading = store.addReading({ deviceId, name, tempC: t, humidity: h, moisture: m, status, fanOn });
  res.status(201).json(reading);
});

app.get('/api/readings', (req, res) => {
  const limit = Math.min(Number(req.query.limit) || 200, 2000);
  res.json(store.getReadings({ limit, deviceId: req.query.deviceId }));
});

// Combined snapshot for the dashboard
app.get('/api/latest', (req, res) => {
  res.json({
    latest: store.getLatest(req.query.deviceId),
    config: store.getConfig(),
    devices: store.getDevices(),
  });
});

app.get('/api/alerts', (req, res) => res.json(store.getAlerts(Number(req.query.limit) || 50)));

app.get('/api/config', (req, res) => res.json(store.getConfig()));
app.put('/api/config', (req, res) => {
  try {
    res.json(store.setConfig(req.body || {}));
  } catch (e) {
    res.status(400).json({ error: e.message });
  }
});

app.listen(PORT, () => {
  console.log(`Ragi Monitor backend running -> http://localhost:${PORT}`);
});
