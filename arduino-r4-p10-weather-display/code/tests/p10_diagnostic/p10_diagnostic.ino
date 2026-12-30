// P10 (HUB12) diagnostic for the Arduino UNO R4 WiFi, one panel.
// Tries to switch all LEDs on and cycles through the 4 OE/DATA polarity
// combinations every 5 seconds.
// Serial Monitor: 115200 baud. When the panel lights up, check which combo was
// running and use those OE_ON / DATA_ON values in the main sketch.

#define PIN_OE   9
#define PIN_A    6
#define PIN_B    7
#define PIN_CLK  13
#define PIN_LAT  8
#define PIN_R    11

#define BITS_PER_SCAN 128   // 1 panel = 128 bits per scan row
#define COMBO_MS      5000

int oeOn = HIGH;     // level that enables the outputs
int dataOn = LOW;    // data level that lights an LED

void setCombo(int c) {
  oeOn   = (c & 1) ? LOW : HIGH;
  dataOn = (c & 2) ? HIGH : LOW;
  Serial.print("Combo ");
  Serial.print(c);
  Serial.print("  OE_ON=");
  Serial.print(oeOn == HIGH ? "HIGH" : "LOW");
  Serial.print("  DATA_ON=");
  Serial.println(dataOn == HIGH ? "HIGH" : "LOW");
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("P10 diagnostic start");
  const int pins[] = {PIN_OE, PIN_A, PIN_B, PIN_CLK, PIN_LAT, PIN_R};
  for (int p : pins) { pinMode(p, OUTPUT); digitalWrite(p, LOW); }
  setCombo(0);
}

void loop() {
  static byte scan = 0;
  static unsigned long lastCombo = 0, lastAlive = 0;
  static int combo = 0;

  if (millis() - lastCombo >= COMBO_MS) {
    lastCombo = millis();
    setCombo(combo);
    combo = (combo + 1) & 3;
  }
  if (millis() - lastAlive >= 1000) {
    lastAlive = millis();
    Serial.println("alive");
  }

  int offLevel = (oeOn == HIGH) ? LOW : HIGH;
  digitalWrite(PIN_OE, offLevel);
  for (int i = 0; i < BITS_PER_SCAN; i++) {
    digitalWrite(PIN_R, dataOn);
    digitalWrite(PIN_CLK, HIGH);
    digitalWrite(PIN_CLK, LOW);
  }
  digitalWrite(PIN_LAT, HIGH);
  digitalWrite(PIN_LAT, LOW);
  digitalWrite(PIN_A, scan & 1);
  digitalWrite(PIN_B, (scan >> 1) & 1);
  digitalWrite(PIN_OE, oeOn);
  delayMicroseconds(1500);
  scan = (scan + 1) & 3;
}
