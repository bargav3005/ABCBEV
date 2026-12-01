// Adaptive battery cell balancer - Arduino Nano
// 4 x 12 V cells in series, flying-capacitor (switched-capacitor) balancing.
//
// Pins
//   A0..A3 : voltage dividers on B1+..B4+ (taps N1..N4)
//   A4/A5  : OLED SDA/SCL (SSD1306, 0x3C)
//   A6     : ACS712 5 A module OUT
//   D2     : DS18B20 one-wire bus (4.7k pull-up to 5 V), one probe per cell
//   D3..D7 : SW0..SW4 (PhotoMOS LED inputs through 680 ohm), HIGH = switch closed
//
// Cell k (0..3) is connected across the flying capacitor by closing SW[k] + SW[k+1].
// Only one cell's pair is ever closed, and all switches open between phases.

#include <Arduino.h>
#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------------- pins ----------------
const uint8_t SW_PIN[5]    = {3, 4, 5, 6, 7};
const uint8_t TAP_PIN[4]   = {A0, A1, A2, A3};
const uint8_t ACS_PIN      = A6;
const uint8_t ONE_WIRE_PIN = 2;

// ---------------- sensing ----------------
const float ADC_REF       = 5.0f;                       // Nano supply, measure it and adjust
const float TAP_RATIO[4]  = {3.0f, 5.7f, 9.2f, 11.0f};  // (Rtop+10k)/10k for 20k, 47k, 82k, 100k
const float ACS_ZERO_V    = 2.5f;                       // ACS712 output at 0 A
const float ACS_V_PER_A   = 0.185f;                     // 5 A module

// ---------------- balancer settings ----------------
const float    START_DIFF_V = 0.050f;   // start balancing above this spread
const float    STOP_DIFF_V  = 0.020f;   // stop below this spread (hysteresis)
const float    MAX_TEMP_C   = 45.0f;    // no balancing above this
const float    CELL_MIN_V   = 6.0f;     // sanity window for a "12 V" cell
const float    CELL_MAX_V   = 15.0f;
const uint16_t SETTLE_MS    = 2;        // wait after opening everything, before reading
const uint16_t CLOSED_MS    = 4;        // time each phase stays closed (PhotoMOS turn-on ~1.3 ms)
const uint16_t GAP_MS       = 1;        // all-off gap between phases (break-before-make)
const uint8_t  READ_EVERY   = 10;       // re-measure cells every N balancing cycles

// ---------------- objects ----------------
OneWire            oneWire(ONE_WIRE_PIN);
DallasTemperature  sensors(&oneWire);
Adafruit_SSD1306   oled(128, 64, &Wire, -1);

// ---------------- state ----------------
float   cell[4]  = {0, 0, 0, 0};
float   tempC[4] = {-127, -127, -127, -127};
float   currentA = 0;
uint8_t hiCell = 0, loCell = 0;
bool    balancing = false, sane = false, hot = false;
uint8_t cycleCount = 0;

unsigned long tLastReq = 0, tReq = 0, tLastDisp = 0;
bool tPending = false;

// ---------------- switches ----------------
void allOff() {
  for (uint8_t i = 0; i < 5; i++) digitalWrite(SW_PIN[i], LOW);
}

void closeCell(uint8_t k) {          // never call with two different cells at once
  digitalWrite(SW_PIN[k], HIGH);
  digitalWrite(SW_PIN[k + 1], HIGH);
}

// ---------------- measurements ----------------
float adcVolts(uint8_t pin) {
  uint16_t sum = 0;
  for (uint8_t i = 0; i < 4; i++) sum += analogRead(pin);
  return (sum / 4.0f) * ADC_REF / 1023.0f;
}

void readCells() {                   // call only while all switches are open
  float prevTap = 0;
  for (uint8_t i = 0; i < 4; i++) {
    float tap = adcVolts(TAP_PIN[i]) * TAP_RATIO[i];   // volts from pack - to node N(i+1)
    cell[i] = tap - prevTap;                           // this cell = difference of adjacent taps
    prevTap = tap;
  }
  sane = true;
  for (uint8_t i = 0; i < 4; i++)
    if (cell[i] < CELL_MIN_V || cell[i] > CELL_MAX_V) sane = false;

  hiCell = loCell = 0;
  for (uint8_t i = 1; i < 4; i++) {
    if (cell[i] > cell[hiCell]) hiCell = i;
    if (cell[i] < cell[loCell]) loCell = i;
  }
  float spread = cell[hiCell] - cell[loCell];
  if (!balancing && spread > START_DIFF_V) balancing = true;
  else if (balancing && spread < STOP_DIFF_V) balancing = false;
}

void serviceTemps() {                // non-blocking DS18B20 handling
  unsigned long now = millis();
  if (!tPending && now - tLastReq >= 2000) {
    sensors.requestTemperatures();
    tReq = now;
    tPending = true;
  } else if (tPending && now - tReq >= 250) {          // 10-bit conversion ~190 ms
    hot = false;
    for (uint8_t i = 0; i < 4; i++) {
      tempC[i] = sensors.getTempCByIndex(i);
      if (tempC[i] > -100 && tempC[i] > MAX_TEMP_C) hot = true;
    }
    tPending = false;
    tLastReq = now;
  }
}

// ---------------- display ----------------
void updateDisplay() {
  unsigned long now = millis();
  if (now - tLastDisp < 500) return;
  tLastDisp = now;

  currentA = (adcVolts(ACS_PIN) - ACS_ZERO_V) / ACS_V_PER_A;

  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  for (uint8_t i = 0; i < 4; i++) {
    oled.setCursor(0, i * 9);
    oled.print(F("B")); oled.print(i + 1); oled.print(F(" "));
    oled.print(cell[i], 2); oled.print(F("V "));
    if (tempC[i] > -100) { oled.print(tempC[i], 0); oled.print(F("C")); }
    else                 { oled.print(F("--")); }
  }
  oled.setCursor(0, 38);
  oled.print(F("I ")); oled.print(currentA, 2); oled.print(F("A"));
  oled.setCursor(0, 47);
  if (!sane)            oled.print(F("CHECK TAPS"));
  else if (hot)         oled.print(F("TOO HOT - OFF"));
  else if (balancing) { oled.print(F("BAL B")); oled.print(hiCell + 1);
                        oled.print(F(">B"));    oled.print(loCell + 1); }
  else                  oled.print(F("BALANCED"));
  oled.setCursor(0, 56);
  oled.print(F("dV ")); oled.print(cell[hiCell] - cell[loCell], 3); oled.print(F("V"));
  oled.display();

  Serial.print(cell[0], 2); Serial.print(',');
  Serial.print(cell[1], 2); Serial.print(',');
  Serial.print(cell[2], 2); Serial.print(',');
  Serial.print(cell[3], 2); Serial.print(',');
  Serial.println(currentA, 2);
}

// ---------------- Arduino entry points ----------------
void setup() {
  for (uint8_t i = 0; i < 5; i++) { pinMode(SW_PIN[i], OUTPUT); digitalWrite(SW_PIN[i], LOW); }
  Serial.begin(115200);

  Wire.begin();
  Wire.setClock(400000);
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) Serial.println(F("OLED not found"));

  sensors.begin();
  sensors.setResolution(10);
  sensors.setWaitForConversion(false);

  allOff();
  delay(SETTLE_MS);
  readCells();
}

void loop() {
  allOff();                                   // start every pass with everything open

  serviceTemps();
  updateDisplay();

  if (cycleCount == 0) {
    delay(SETTLE_MS);
    readCells();
  }
  cycleCount = (cycleCount + 1) % READ_EVERY;

  if (!(sane && !hot && balancing)) {         // nothing to do: stay open
    delay(10);
    return;
  }

  closeCell(hiCell);  delay(CLOSED_MS);       // phase 1: C_fly charges from the highest cell
  allOff();           delay(GAP_MS);          // break before make
  closeCell(loCell);  delay(CLOSED_MS);       // phase 2: C_fly gives charge to the lowest cell
  allOff();           delay(GAP_MS);
}
