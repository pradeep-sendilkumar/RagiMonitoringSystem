# Ragi Grain Storage Monitoring System

An automated monitor that protects stored ragi (finger millet) from spoiling in humid /
rainy conditions. It senses the storage environment, shows a clear status, raises an alarm,
and runs a fan to dry the air — **Detect → Decide → Act → Verify**.

## Parts

- **Hardware (ESP32):** DHT11 temp/humidity sensor, green/yellow/red status LEDs, a passive
  buzzer, and a 12 V DC fan driven through a 2N2222 transistor. Firmware in `firmware/`.
- **Web app:** this `backend/` (Node/Express API + dashboard) that the ESP32 will POST to over WiFi.
- **Simulator:** `simulator/` fakes an ESP32 so the web app works before the hardware is connected.

## Run the web app

```bash
cd backend
npm install
npm start
```

Open **http://localhost:3000** — the dashboard.

In a second terminal, start the simulator so there's live data:

```bash
cd backend
npm run sim
```

You'll see the status cycle SAFE → WARNING → DANGER (a simulated rainy spike) and back, with
the fan turning on during danger, charts updating, and alerts appearing.

## API

| Method | Path | Purpose |
|---|---|---|
| POST | `/api/readings` | ingest a reading `{deviceId, tempC, humidity, moisture?, status?, fanOn?}` |
| GET | `/api/latest` | newest reading + config + device list |
| GET | `/api/readings?limit=` | history |
| GET | `/api/alerts` | alert log |
| GET/PUT | `/api/config` | thresholds |
| GET | `/api/health` | health check |

## Notes

- Thresholds (humidity warn 60 / danger 70, temp warn 35 / danger 40) are **placeholders** to
  validate against real ragi storage guidance.
- Storage is an in-memory + JSON-file store (`backend/data/`); can be swapped for SQLite later.
- Next step: add WiFi to the ESP32 firmware so it POSTs real readings to `/api/readings`.
