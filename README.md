# 🌿 Smart Irrigation Dashboard

A complete Smart Irrigation System project with Arduino hardware, a Node.js backend, and a browser-based dashboard.

## Project Summary

This repo is built for a smart garden irrigation setup that monitors sensors and controls a pump.

- **Arduino** reads sensor values and sends them over serial.
- **Backend** listens to serial data, provides JSON APIs, and serves the dashboard.
- **Frontend** displays live values, gauges, charts, alerts, and pump control.

## Repository Structure

```
smart-irrigation/
├── arduino/
│   └── smart_irrigation.ino    # Arduino sketch for sensors and pump control
├── backend/
│   ├── server.js              # Node.js server and API implementation
│   ├── package.json           # Backend dependencies and scripts
│   └── package-lock.json      # Dependency lockfile
├── frontend/
│   └── public/
│       └── index.html         # Dashboard UI, styles, and browser logic
└── README.md                  # Project documentation
```

## Component Details

### `arduino/smart_irrigation.ino`

Contains:
- sensor pin assignments for soil moisture, water level, DHT11, LDR, and relay
- reading and filtering sensor values
- automatic pump control logic
- manual pump override via serial commands
- serial output format for backend consumption

### `backend/server.js`

Contains:
- Express server setup
- serving `frontend/public` as static files
- serial connection to Arduino with `serialport`
- API endpoints:
  - `GET /data`
  - `GET /history`
  - `POST /pump`
- demo mode if Arduino is not connected
- data history tracking for chart display

### `frontend/public/index.html`

Contains:
- dashboard layout and styling
- Chart.js usage for live trends
- polling logic for `/data` and `/history`
- manual pump toggle and alert handling
- UI state updates for soil, water, temperature, humidity, light, and pump

## How It Works

1. The Arduino sends one CSV line per second containing:
   `soil,temperature,humidity,waterLevel,lightStatus,pumpStatus`

2. The backend reads that serial data and updates the current sensor state.

3. The frontend repeatedly requests live data and chart history from the backend.

4. When the user toggles the pump manually, the frontend sends a POST to `/pump`.

## Setup Instructions

### 1. Install backend dependencies

```bash
cd backend
npm install
```

### 2. Set the Arduino serial port

Open `backend/server.js` and set the correct port:

```js
const SERIAL_PORT = process.env.SERIAL_PORT || 'COM7';
```

Or start the server with an environment variable:

```bash
set SERIAL_PORT=COM4
node server.js
```

### 3. Start the backend

```bash
node backend/server.js
```

### 4. Open the dashboard

Visit:

```text
http://localhost:3000
```

## API Endpoints

- `GET /data` — latest sensor readings
- `GET /history` — chart history data
- `POST /pump` — send manual pump state

Example pump command body:

```json
{ "state": 1 }
```

## Notes

- The backend will fall back to demo mode if the Arduino serial port cannot be opened.
- The frontend is served directly from the backend.
- The repository layout is ready for Git tracking.

## Git Setup

To add this folder to Git:

```bash
git init
git add .
git commit -m "Initial smart irrigation dashboard project"
```

If Git is already initialized, use:

```bash
git add README.md
git commit -m "Add project README"
```

## Next Improvements

Possible extensions:
- add WebSocket streaming for faster updates
- store historical data in a database
- support multiple sensor nodes
- add authentication for dashboard access

The backend sends `'1'` or `'0'` over serial to Arduino.
Make sure the Arduino sketch's `Serial.read()` section is present.

---

## 🐛 Troubleshooting

| Problem | Solution |
|---------|----------|
| "Cannot open serial port" | Check COM port number, make sure no other app (Arduino IDE Serial Monitor) is using it |
| Dashboard shows no data | Check server console for errors, ensure server is running |
| Pump always ON/OFF | Adjust `SOIL_DRY_THRESHOLD` in the Arduino sketch |
| DHT11 shows 0 | Check wiring, ensure 10kΩ pull-up resistor on data pin |
| Charts not loading | Clear browser cache, ensure Chart.js CDN loads |

---

## 📦 All Required npm Packages

```bash
npm install express serialport @serialport/parser-readline cors
```

Optional (for auto-restart during development):
```bash
npm install -D nodemon
npm run dev    # uses nodemon
```

---

## 🎓 College Demo Tips

1. Run the server before the demo; keep terminal visible to show live data
2. Demo mode (no Arduino) works perfectly for UI demonstrations
3. Open DevTools Network tab to show `/data` API calls live
4. Use a phone as second browser to demonstrate responsiveness
5. The alert system triggers automatically — dry the soil sensor in air to demo it

---

*Built with Node.js · Express · SerialPort · Chart.js · Arduino UNO*
