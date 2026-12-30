// Real-time weather and gas-level display
// Arduino UNO R4 WiFi + DHT11 + MQ-2 driving P10 red LED panels (HUB12)
//
// Default layout: 4 panels (2 wide x 2 high) = 64x32 pixels, 4 text lines:
// temperature, humidity, gas level, status.
// Other layouts: 1 panel (PANELS_WIDE 1, PANELS_HIGH 1)
//                2 panels in a row (PANELS_WIDE 2, PANELS_HIGH 1)
//
// Serial Monitor: 115200 baud

#include <DHT.h>

// 1 = hardware SPI (D11 = DATA, D13 = CLK): fast and stable.
// Set to 0 to use the slower bit-banged output if the display stays blank.
#define USE_HW_SPI   1

// 1 = show 1 2 3 4 on the panels instead of the weather (use it to check the panel order)
#define TEST_NUMBERS 0
#if USE_HW_SPI
#include <SPI.h>
#endif

#define PANELS_WIDE  2
#define PANELS_HIGH  2

// Signal polarity of the panel. Use the combination that lit the panel
// in the p10_diagnostic sketch:
//   Combo 0: OE_ON HIGH, DATA_ON LOW   (default)
//   Combo 1: OE_ON LOW,  DATA_ON LOW
//   Combo 2: OE_ON HIGH, DATA_ON HIGH
//   Combo 3: OE_ON LOW,  DATA_ON HIGH
#define OE_ON    HIGH
#define DATA_ON  LOW

#define DHT_PIN     2
#define MQ_PIN      A0
#define GOOD_BELOW  250    // MQ-2 raw ADC value, calibrate for your sensor
#define OK_BELOW    450
#define SENSOR_MS   3000
#define PAGE_MS     3000

#define PIN_OE   9
#define PIN_A    6
#define PIN_B    7
#define PIN_CLK  13
#define PIN_LAT  8
#define PIN_R    11

#define OE_OFF    (OE_ON == HIGH ? LOW : HIGH)
#define DATA_OFF  (DATA_ON == HIGH ? LOW : HIGH)

#define NPAN   (PANELS_WIDE * PANELS_HIGH)
#define WIDTH  (32 * PANELS_WIDE)
#define HEIGHT (16 * PANELS_HIGH)
#define BYTES  (WIDTH / 8)

// ORDER[screen position] = chain index of the panel at that position.
// Screen positions: 0 top-left, 1 top-right, 2 bottom-left, 3 bottom-right.
// Chain index 0 is the panel closest to the Arduino.
const byte ORDER[4] = {1, 0, 3, 2};   // this build chains right to left. Use {0, 1, 2, 3} for a left-to-right chain.

DHT dht(DHT_PIN, DHT11);
uint8_t fb[HEIGHT][BYTES];

float tempC = NAN, hum = NAN;
int aqi = 0;
bool aqiInit = false;
int page = 0;

const char CHARS[] = "0123456789THAQICGODKB:%-";
const uint8_t FONT[][5] = {
  {0x3E,0x51,0x49,0x45,0x3E},{0x00,0x42,0x7F,0x40,0x00},{0x42,0x61,0x51,0x49,0x46},
  {0x21,0x41,0x45,0x4B,0x31},{0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},
  {0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},{0x36,0x49,0x49,0x49,0x36},
  {0x06,0x49,0x49,0x29,0x1E},
  {0x01,0x01,0x7F,0x01,0x01},{0x7F,0x08,0x08,0x08,0x7F},{0x7E,0x11,0x11,0x11,0x7E},
  {0x3E,0x41,0x51,0x21,0x5E},{0x00,0x41,0x7F,0x41,0x00},{0x3E,0x41,0x41,0x41,0x22},
  {0x3E,0x41,0x49,0x49,0x7A},{0x3E,0x41,0x41,0x41,0x3E},{0x7F,0x41,0x41,0x22,0x1C},
  {0x7F,0x08,0x14,0x22,0x41},{0x7F,0x49,0x49,0x49,0x36},
  {0x00,0x36,0x36,0x00,0x00},{0x23,0x13,0x08,0x64,0x62},{0x08,0x08,0x08,0x08,0x08}
};

void drawChar(int x, int y, char c) {
  const char *p = strchr(CHARS, c);
  if (!p || !c) return;
  int n = p - CHARS;
  for (int i = 0; i < 5; i++)
    for (int j = 0; j < 7; j++)
      if (FONT[n][i] & (1 << j)) {
        int px = x + i, py = y + j;
        if (px >= 0 && px < WIDTH && py >= 0 && py < HEIGHT)
          fb[py][px / 8] |= 0x80 >> (px % 8);
      }
}

void drawCenteredIn(int x0, int w, int y, const String &s) {
  int x = x0 + (w - ((int)s.length() * 6 - 1)) / 2;
  if (x < x0) x = x0;
  for (unsigned int i = 0; i < s.length(); i++) drawChar(x + i * 6, y, s[i]);
}

void drawCentered(int y, const String &s) {
  drawCenteredIn(0, WIDTH, y, s);
}

void refresh() {
  static byte s = 0;
  for (int c = NPAN - 1; c >= 0; c--) {      // farthest panel first
    int pos = 0;
    for (int i = 0; i < NPAN; i++) if (ORDER[i] == c) pos = i;
    int bx = (pos % PANELS_WIDE) * 4;
    int oy = (pos / PANELS_WIDE) * 16;
    for (int xb = 0; xb < 4; xb++)
      for (int k = 3; k >= 0; k--) {
        uint8_t v = fb[oy + s + 4 * k][bx + xb];
#if USE_HW_SPI
        SPI.transfer(DATA_ON == HIGH ? v : (uint8_t)~v);
#else
        for (int b = 7; b >= 0; b--) {
          digitalWrite(PIN_R, ((v >> b) & 1) ? DATA_ON : DATA_OFF);
          digitalWrite(PIN_CLK, HIGH);
          digitalWrite(PIN_CLK, LOW);
        }
#endif
      }
  }
  digitalWrite(PIN_OE, OE_OFF);
  digitalWrite(PIN_LAT, HIGH);
  digitalWrite(PIN_LAT, LOW);
  digitalWrite(PIN_A, s & 1);
  digitalWrite(PIN_B, (s >> 1) & 1);
  digitalWrite(PIN_OE, OE_ON);
  delayMicroseconds(800);
  s = (s + 1) & 3;
}

const char *statusText() {
  return aqi < GOOD_BELOW ? "GOOD" : (aqi < OK_BELOW ? "OK" : "BAD");
}

void readSensors() {
  digitalWrite(PIN_OE, OE_OFF);   // display off while the (blocking) DHT read runs
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (!isnan(t)) tempC = t;       // keep the last valid value if a read fails
  if (!isnan(h)) hum = h;
  long sum = 0;
  for (int i = 0; i < 8; i++) sum += analogRead(MQ_PIN);
  int raw = sum / 8;
  aqi = aqiInit ? (aqi * 3 + raw) / 4 : raw;   // moving average so the value does not jump
  aqiInit = true;
  Serial.print("T="); Serial.print(tempC);
  Serial.print(" H="); Serial.print(hum);
  Serial.print(" AQI="); Serial.println(aqi);
}

void draw() {
  memset(fb, 0, sizeof(fb));
#if TEST_NUMBERS
  for (int p = 0; p < NPAN; p++)
    drawChar((p % PANELS_WIDE) * 32 + 13, (p / PANELS_WIDE) * 16 + 4, '1' + p);
  return;
#endif
  String T = isnan(tempC) ? String("--") : String((int)round(tempC));
  String H = isnan(hum)   ? String("--") : String((int)round(hum));
  int a = aqi > 999 ? 999 : aqi;
#if NPAN == 1
  if (page == 0) {
    drawCentered(0, "T:" + T + "C");
    drawCentered(8, "H:" + H + "%");
  } else {
    drawCentered(0, "AQ" + String(a));
    drawCentered(8, statusText());
  }
#elif NPAN == 2 && PANELS_HIGH == 1
  // 2 panels in a row (64x16): left panel = temperature/humidity, right panel = gas level/status
  drawCenteredIn(0, 32, 0, "T:" + T + "C");
  drawCenteredIn(0, 32, 8, "H:" + H + "%");
  drawCenteredIn(32, 32, 0, "AQ" + String(a));
  drawCenteredIn(32, 32, 8, statusText());
#else
  drawCentered(0,  "T:" + T + "C");
  drawCentered(8,  "H:" + H + "%");
  drawCentered(16, "AQI:" + String(a));
  drawCentered(24, statusText());
#endif
}

void setup() {
  Serial.begin(115200);
  const int pins[] = {PIN_OE, PIN_A, PIN_B, PIN_CLK, PIN_LAT, PIN_R};
  for (int p : pins) { pinMode(p, OUTPUT); digitalWrite(p, LOW); }
#if USE_HW_SPI
  SPI.begin();
  SPI.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
#endif
  analogReadResolution(10);
  dht.begin();
  readSensors();
  draw();
}

void loop() {
  static unsigned long lastSensor = 0, lastPage = 0;
  unsigned long now = millis();
  if (now - lastSensor >= SENSOR_MS) {
    lastSensor = now;
    readSensors();
    draw();
  }
  if (now - lastPage >= PAGE_MS) {
    lastPage = now;
    page ^= 1;
    draw();
  }
  refresh();
}
