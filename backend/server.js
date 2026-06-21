const path = require('path');
const express = require('express');
const cors = require('cors');
const { SerialPort } = require('serialport');
const { ReadlineParser } = require('@serialport/parser-readline');

const PORT = process.env.PORT || 3000;
const SERIAL_PORT = process.env.SERIAL_PORT || 'COM7';
const BAUD_RATE = process.env.BAUD_RATE ? Number(process.env.BAUD_RATE) : 9600;
const FRONTEND_PATH = path.join(__dirname, '..', 'frontend', 'public');

const app = express();
app.use(cors());
app.use(express.json());
app.use(express.static(FRONTEND_PATH));

let isArduinoConnected = false;
let manualCommand = null;
const history = [];
let latest = {
  connected: false,
  soil: 0,
  soilPercent: 0,
  temperature: 0,
  humidity: 0,
  waterLevel: 0,
  waterPercent: 0,
  light: 0,
  pump: 0,
  timestamp: new Date().toISOString(),
};

function clamp(value, min, max) {
  return Math.max(min, Math.min(max, value));
}

function soilToPercent(raw) {
  return clamp(Math.round(((1023 - raw) / 1023) * 100), 0, 100);
}

function waterToPercent(raw) {
  return clamp(Math.round((raw / 1023) * 100), 0, 100);
}

function addHistory(record) {
  history.push(record);
  if (history.length > 30) history.shift();
}

function createHistoryPayload() {
  const labels = history.map((item) => new Date(item.timestamp).toLocaleTimeString());
  return {
    labels,
    soil: history.map((item) => item.soilPercent),
    temperature: history.map((item) => item.temperature),
  };
}

function updateLatest(fields) {
  latest = {
    ...latest,
    ...fields,
    soilPercent: soilToPercent(fields.soil ?? latest.soil),
    waterPercent: waterToPercent(fields.waterLevel ?? latest.waterLevel),
    timestamp: new Date().toISOString(),
  };
  addHistory(latest);
}

const port = new SerialPort({
  path: SERIAL_PORT,
  baudRate: BAUD_RATE,
  autoOpen: false,
});

const parser = port.pipe(new ReadlineParser({ delimiter: '\n' }));

parser.on('data', (line) => {
  const trimmed = line.trim();
  if (!trimmed) return;

  const parts = trimmed.split(',').map(Number);
  if (parts.length !== 6 || parts.some((value) => Number.isNaN(value))) {
    console.warn('Ignoring malformed serial line:', trimmed);
    return;
  }

  const [soil, temperature, humidity, waterLevel, light, pump] = parts;

  updateLatest({
    connected: true,
    soil,
    temperature,
    humidity,
    waterLevel,
    light,
    pump,
  });
});

function startSerial() {
  console.log(`🔌 Connecting to Arduino on ${SERIAL_PORT} at ${BAUD_RATE} baud...`);
  port.open((err) => {
    if (err) {
      console.error('❌ Serial port failed to open:', err.message);
      console.warn('⚠️ Running in demo mode without Arduino serial connection.');
      isArduinoConnected = false;
      return;
    }

    isArduinoConnected = true;
    console.log('✅ Connected to Arduino');
  });
}

port.on('error', (err) => {
  console.error('❌ Serial error:', err.message);
  isArduinoConnected = false;
});

app.get('/data', (req, res) => {
  res.json(latest);
});

app.get('/history', (req, res) => {
  res.json(createHistoryPayload());
});

app.post('/pump', (req, res) => {
  const state = Number(req.body?.state);
  if (![0, 1].includes(state)) {
    return res.status(400).json({ error: 'state must be 0 or 1' });
  }

  manualCommand = state;
  const command = state === 1 ? '1' : '0';

  if (isArduinoConnected) {
    port.write(command, (err) => {
      if (err) {
        console.error('❌ Failed to send pump command:', err.message);
        return res.status(500).json({ error: 'Failed to send command to Arduino' });
      }
      res.json({ ok: true, state });
    });
  } else {
    console.warn('⚠️ Pump command received while Arduino is disconnected. Demo mode active.');
    res.json({ ok: true, state, demo: true });
  }
});

app.get('*', (req, res) => {
  res.sendFile(path.join(FRONTEND_PATH, 'index.html'));
});

app.listen(PORT, () => {
  console.log(`🌿 Smart Irrigation Dashboard backend running on http://localhost:${PORT}`);
  startSerial();
});
