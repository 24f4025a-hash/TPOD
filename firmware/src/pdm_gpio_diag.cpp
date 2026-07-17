#include <Arduino.h>

#ifndef PDM_CLK_PIN
#define PDM_CLK_PIN 10
#endif

#ifndef PDM_DATA_PIN
#define PDM_DATA_PIN 11
#endif

#ifndef PDM_CLK_HZ
#define PDM_CLK_HZ 1024000
#endif

namespace {
constexpr int kLedcChannel = 0;
constexpr int kLedcResolutionBits = 2;
constexpr int kSamples = 50000;

void startPdmClock() {
  ledcSetup(kLedcChannel, PDM_CLK_HZ, kLedcResolutionBits);
  ledcAttachPin(PDM_CLK_PIN, kLedcChannel);
  ledcWrite(kLedcChannel, 2);  // 50% duty with 2-bit resolution.
}

void printDiag() {
  int highs = 0;
  int lows = 0;
  int transitions = 0;
  int previous = digitalRead(PDM_DATA_PIN);
  const unsigned long startUs = micros();

  for (int i = 0; i < kSamples; ++i) {
    const int value = digitalRead(PDM_DATA_PIN);
    if (value) {
      ++highs;
    } else {
      ++lows;
    }
    if (value != previous) {
      ++transitions;
      previous = value;
    }
  }

  const unsigned long elapsedUs = micros() - startUs;
  const float highRatio = static_cast<float>(highs) / static_cast<float>(kSamples);
  Serial.printf("DAT diag: highs=%d lows=%d high_ratio=%.3f transitions=%d elapsed_us=%lu clk=G%d data=G%d\n",
                highs,
                lows,
                highRatio,
                transitions,
                elapsedUs,
                PDM_CLK_PIN,
                PDM_DATA_PIN);
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(1200);
  pinMode(PDM_DATA_PIN, INPUT);
  startPdmClock();
  Serial.printf("\nPDM_GPIO_DIAG clk=G%d data=G%d clk_hz=%d\n", PDM_CLK_PIN, PDM_DATA_PIN, PDM_CLK_HZ);
  Serial.println("If DAT is alive, high_ratio should not be exactly 0.000 or 1.000 and transitions should be non-zero.");
}

void loop() {
  printDiag();
  delay(500);
}
