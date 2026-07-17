#include <Arduino.h>

#ifndef TFT_BLK_PIN
#define TFT_BLK_PIN 9
#endif

#ifndef TFT_BLK_ACTIVE
#define TFT_BLK_ACTIVE 1
#endif

namespace {
constexpr int kOtherLcdPins[] = {4, 5, 6, 7, 8};

void setBacklight(bool on) {
  const bool level = TFT_BLK_ACTIVE ? on : !on;
  digitalWrite(TFT_BLK_PIN, level ? HIGH : LOW);
  Serial.printf("BLK %s GPIO%d level=%d\n", on ? "ON" : "OFF", TFT_BLK_PIN, level ? 1 : 0);
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(1000);

  for (int pin : kOtherLcdPins) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }

  pinMode(TFT_BLK_PIN, OUTPUT);
  Serial.println();
  Serial.println("TPOD_LCD_BACKLIGHT_DIAG");
  Serial.printf("BLK GPIO%d active=%d\n", TFT_BLK_PIN, TFT_BLK_ACTIVE);
}

void loop() {
  setBacklight(true);
  delay(1500);
  setBacklight(false);
  delay(1500);
}
