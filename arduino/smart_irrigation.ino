/*
 * ================================================================
 *  Smart Irrigation System — Arduino UNO Sketch
 * ================================================================
 *
 *  WIRING SUMMARY:
 *   Soil Moisture Sensor  → A0  (analog output)
 *   Water Level Sensor    → A1  (analog output)
 *   DHT11 Sensor          → D2  (digital, data pin)
 *   LDR Module            → D7  (digital output from module)
 *   Relay Module          → D8  (INPUT pin of relay board)
 *
 *  LIBRARY NEEDED:
 *   Install "DHT sensor library" by Adafruit in Arduino IDE
 *   (Sketch → Include Library → Manage Libraries → search DHT)
 *
 *  SERIAL FORMAT SENT (one line per second):
 *   soil,temperature,humidity,waterLevel,lightStatus,pumpStatus
 *   Example: 720,28,60,400,1,0
 *
 *  PUMP LOGIC:
 *   Pump turns ON when soil is DRY  (soil > 600)
 *                 AND water is AVAILABLE (waterLevel > 300)
 *
 *  MANUAL OVERRIDE:
 *   Send '1' over Serial to force pump ON
 *   Send '0' over Serial to force pump OFF
 *   Send 'A' over Serial to return to AUTO mode
 * ================================================================
 */

#include <DHT.h>

// ── Pin definitions ──────────────────────────────────────────
#define SOIL_PIN    A0    // Soil moisture sensor (analog)
#define WATER_PIN   A1    // Water level sensor (analog)
#define DHT_PIN     2     // DHT11 data pin
#define LDR_PIN     7     // LDR module (digital)
#define RELAY_PIN   8     // Relay IN pin (controls pump)

// ── DHT sensor setup ─────────────────────────────────────────
#define DHT_TYPE DHT11
DHT dht(DHT_PIN, DHT_TYPE);

// ── Thresholds (tune these for your specific sensors) ────────
const int SOIL_DRY_THRESHOLD  = 600;  // Above = dry soil
const int WATER_MIN_THRESHOLD = 300;  // Below = not enough water

// ── State variables ──────────────────────────────────────────
bool manualMode  = false;
bool manualPump  = false;
bool pumpRunning = false;

void setup() {
  Serial.begin(9600);      // MUST match server.js BAUD_RATE

  pinMode(LDR_PIN,   INPUT);
  pinMode(RELAY_PIN, OUTPUT);

  digitalWrite(RELAY_PIN, LOW);  // Pump OFF at startup

  dht.begin();

  Serial.println("Smart Irrigation System Starting...");
  delay(2000); // Give DHT11 time to stabilise
}

void loop() {
  // ── 1. Read all sensors ──────────────────────────────────
  int  soilRaw    = analogRead(SOIL_PIN);      // 0-1023
  int  waterRaw   = analogRead(WATER_PIN);     // 0-1023
  int  lightState = digitalRead(LDR_PIN);      // 0 or 1
  float temp      = dht.readTemperature();     // Celsius
  float humidity  = dht.readHumidity();

  // DHT11 can sometimes fail — use 0 as fallback
  if (isnan(temp))     temp     = 0;
  if (isnan(humidity)) humidity = 0;

  // ── 2. Check for manual command from Serial ───────────────
  //  The Node.js backend sends '0', '1', or 'A'
  if (Serial.available() > 0) {
    char cmd = Serial.read();
    if (cmd == '1') {
      manualMode = true;
      manualPump = true;
    } else if (cmd == '0') {
      manualMode = true;
      manualPump = false;
    } else if (cmd == 'A') {
      manualMode = false;  // Return to automatic
    }
  }

  // ── 3. Decide pump state ─────────────────────────────────
  if (manualMode) {
    pumpRunning = manualPump;
  } else {
    // AUTO: pump ON if soil is dry AND water is available
    bool isDry      = (soilRaw > SOIL_DRY_THRESHOLD);
    bool hasWater   = (waterRaw > WATER_MIN_THRESHOLD);
    pumpRunning     = isDry && hasWater;
  }

  // ── 4. Drive the relay ───────────────────────────────────
  //  Most relay boards are active-LOW:
  //    HIGH → relay OFF (pump off)
  //    LOW  → relay ON  (pump on)
  //  If your relay is active-HIGH, swap HIGH and LOW below.
  digitalWrite(RELAY_PIN, pumpRunning ? LOW : HIGH);

  // ── 5. Send data over Serial ─────────────────────────────
  //  Format: soil,temperature,humidity,waterLevel,lightStatus,pumpStatus
  Serial.print(soilRaw);          Serial.print(",");
  Serial.print((int)temp);        Serial.print(",");
  Serial.print((int)humidity);    Serial.print(",");
  Serial.print(waterRaw);         Serial.print(",");
  Serial.print(lightState);       Serial.print(",");
  Serial.println(pumpRunning ? 1 : 0);

  delay(1000);  // Send one reading per second
}
