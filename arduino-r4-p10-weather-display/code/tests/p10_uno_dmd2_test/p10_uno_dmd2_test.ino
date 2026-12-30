// P10 (HUB12) known-good test: Arduino UNO R3 + DMD2 library
// Install "DMD2" (Freetronics) from the Library Manager. Board: Arduino Uno.
// Pins (same as the UNO R4 build): OE D9, A D6, B D7, CLK D13, LAT D8, R/DATA D11, GND GND
// If this shows HELLO / P10 OK, the panel and the wiring are good.

#include <SPI.h>
#include <DMD2.h>
#include <fonts/SystemFont5x7.h>

SoftDMD dmd(1, 1);   // 1 panel

void setup() {
  dmd.setBrightness(255);
  dmd.selectFont(SystemFont5x7);
  dmd.begin();
  dmd.clearScreen();
  dmd.drawString(0, 0, "HELLO");
  dmd.drawString(0, 8, "P10 OK");
}

void loop() {
}
