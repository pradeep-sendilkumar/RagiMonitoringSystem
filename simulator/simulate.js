/*
  Reading simulator — stands in for the ESP32 until WiFi is wired up.
  Posts a reading every 2s, cycling through SAFE -> WARNING -> DANGER (a
  "rainy humidity spike") -> recovery, so the dashboard shows live movement.

  Run (from the backend folder, with the server running):  npm run sim
  Or directly:  node simulator/simulate.js
*/

const API = process.env.API || 'http://localhost:3000/api/readings';
const DEVICE_ID = 'sim-1';
const DEVICE_NAME = 'Simulated store';

let t = 0;

function nextReading() {
  const cycle = t % 40; // ~80s loop
  let h;
  if (cycle < 15) h = 52 + Math.random() * 4;             // safe
  else if (cycle < 22) h = 61 + Math.random() * 6;        // warning
  else if (cycle < 30) h = 73 + Math.random() * 9;        // danger (rainy spike)
  else h = Math.max(54, 80 - (cycle - 29) * 2.6) + Math.random() * 2; // recovering
  t++;
  const temp = 28 + Math.random() * 3;
  return {
    deviceId: DEVICE_ID,
    name: DEVICE_NAME,
    humidity: Math.round(h * 10) / 10,
    tempC: Math.round(temp * 10) / 10,
  };
}

async function tick() {
  const body = nextReading();
  try {
    const res = await fetch(API, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(body),
    });
    const data = await res.json();
    if (res.ok) {
      console.log(`H=${body.humidity}%  T=${body.tempC}°C  ->  ${data.status}  fan=${data.fanOn ? 'ON' : 'off'}`);
    } else {
      console.error('rejected:', data.error);
    }
  } catch (e) {
    console.error('post failed (is the backend running?):', e.message);
  }
}

console.log('Simulator posting to', API, 'every 2s. Press Ctrl+C to stop.');
tick();
setInterval(tick, 2000);
