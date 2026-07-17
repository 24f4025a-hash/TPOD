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
constexpr int kOtherPinA = 10;
constexpr int kOtherPinB = 11;
constexpr int kLedcChannel = 0;
constexpr int kLedcResolutionBits = 2;
constexpr int kSamples = 20000;

struct Stats {
  int highs;
  int lows;
  int transitions;
  unsigned long elapsedUs;
};

Stats samplePin(int pin) {
  Stats stats = {};
  int previous = digitalRead(pin);
  const unsigned long startUs = micros();
  for (int i = 0; i < kSamples; ++i) {
    const int value = digitalRead(pin);
    if (value) {
      ++stats.highs;
    } else {
      ++stats.lows;
    }
    if (value != previous) {
      ++stats.transitions;
      previous = value;
    }
  }
  stats.elapsedUs = micros() - startUs;
  return stats;
}

void printStats(const char *label, int pin, const Stats &stats) {
  const float ratio = static_cast<float>(stats.highs) / static_cast<float>(kSamples);
  Serial.printf("%s G%d: highs=%d lows=%d high_ratio=%.3f transitions=%d elapsed_us=%lu\n",
                label,
                pin,
                stats.highs,
                stats.lows,
                ratio,
                stats.transitions,
                stats.elapsedUs);
}

void probeInputModes(int pin, const char *name) {
  Serial.printf("\n-- input probe %s G%d --\n", name, pin);

  pinMode(pin, INPUT);
  delay(30);
  printStats("FLOAT", pin, samplePin(pin));

  pinMode(pin, INPUT_PULLUP);
  delay(30);
  printStats("PULLUP", pin, samplePin(pin));

  pinMode(pin, INPUT_PULLDOWN);
  delay(30);
  printStats("PULLDOWN", pin, samplePin(pin));

  pinMode(pin, INPUT);
}

void stopClock(int pin) {
  ledcWrite(kLedcChannel, 0);
  ledcDetachPin(pin);
  pinMode(pin, INPUT);
  delay(20);
}

void probeClockedData(int clkPin, int dataPin, const char *label) {
  Serial.printf("\n-- clock probe %s clk=G%d data=G%d --\n", label, clkPin, dataPin);
  pinMode(dataPin, INPUT);
  ledcSetup(kLedcChannel, PDM_CLK_HZ, kLedcResolutionBits);
  ledcAttachPin(clkPin, kLedcChannel);
  ledcWrite(kLedcChannel, 2);
  delay(50);

  for (int i = 0; i < 3; ++i) {
    printStats("CLKED", dataPin, samplePin(dataPin));
    delay(150);
  }

  stopClock(clkPin);
}
}  // namespace

void setup() {
  Serial.begin(115200);
  const unsigned long serialStart = millis();
  while (!Serial && millis() - serialStart < 8000) {
    delay(10);
  }
}

void loop() {
  Serial.println();
  Serial.println("TPOD_MIC_PIN_PROBE");
  Serial.printf("normal: CLK=G%d DAT=G%d clk_hz=%d\n", PDM_CLK_PIN, PDM_DATA_PIN, PDM_CLK_HZ);
  Serial.println("For input probe: PULLUP staying low suggests a strong pulldown/short. PULLDOWN staying high suggests a strong pullup/drive.");
  Serial.println("For clock probe: working PDM should show transitions > 0 and high_ratio not exactly 0.000 or 1.000.");

  probeInputModes(kOtherPinA, "GPIO10");
  probeInputModes(kOtherPinB, "GPIO11");
  probeClockedData(PDM_CLK_PIN, PDM_DATA_PIN, "NORMAL");
  probeClockedData(PDM_DATA_PIN, PDM_CLK_PIN, "SWAPPED");
  Serial.println("\nPROBE_DONE");
  delay(5000);
}
