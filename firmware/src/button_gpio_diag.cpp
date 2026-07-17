#include <Arduino.h>

#ifndef BUTTON_PREV_PIN
#define BUTTON_PREV_PIN 1
#endif

#ifndef BUTTON_NEXT_PIN
#define BUTTON_NEXT_PIN 2
#endif

#ifndef BUTTON_CLEAR_PIN
#define BUTTON_CLEAR_PIN 3
#endif

namespace {
constexpr unsigned long kDebounceMs = 25;
constexpr unsigned long kHeartbeatMs = 1000;

struct ButtonProbe {
  const char *label;
  int pin;
  bool stablePressed;
  bool rawPressed;
  unsigned long changedAt;
  unsigned long pressedAt;
};

ButtonProbe buttons[] = {
    {"SW_MAIN / G1", BUTTON_PREV_PIN, false, false, 0, 0},
    {"SW_A / G2", BUTTON_NEXT_PIN, false, false, 0, 0},
    {"SW_B / G3", BUTTON_CLEAR_PIN, false, false, 0, 0},
};

unsigned long lastHeartbeatAt = 0;

bool readPressed(int pin) {
  return digitalRead(pin) == LOW;
}

void printLevels(const char *prefix) {
  Serial.printf("%s raw: G%d=%d G%d=%d G%d=%d pressed: MAIN=%s A=%s B=%s\n",
                prefix,
                BUTTON_PREV_PIN,
                digitalRead(BUTTON_PREV_PIN),
                BUTTON_NEXT_PIN,
                digitalRead(BUTTON_NEXT_PIN),
                BUTTON_CLEAR_PIN,
                digitalRead(BUTTON_CLEAR_PIN),
                readPressed(BUTTON_PREV_PIN) ? "YES" : "no",
                readPressed(BUTTON_NEXT_PIN) ? "YES" : "no",
                readPressed(BUTTON_CLEAR_PIN) ? "YES" : "no");
}

void setupButton(ButtonProbe &button) {
  pinMode(button.pin, INPUT_PULLUP);
  button.rawPressed = readPressed(button.pin);
  button.stablePressed = button.rawPressed;
  button.changedAt = millis();
  button.pressedAt = button.stablePressed ? button.changedAt : 0;
}

void pollButton(ButtonProbe &button) {
  const unsigned long now = millis();
  const bool rawPressed = readPressed(button.pin);

  if (rawPressed != button.rawPressed) {
    button.rawPressed = rawPressed;
    button.changedAt = now;
  }

  if (rawPressed != button.stablePressed && now - button.changedAt >= kDebounceMs) {
    button.stablePressed = rawPressed;
    if (button.stablePressed) {
      button.pressedAt = now;
      Serial.printf("BUTTON PRESS   %s GPIO%d raw=%d\n",
                    button.label,
                    button.pin,
                    digitalRead(button.pin));
    } else {
      const unsigned long heldMs = button.pressedAt == 0 ? 0 : now - button.pressedAt;
      button.pressedAt = 0;
      Serial.printf("BUTTON RELEASE %s GPIO%d raw=%d held=%lums\n",
                    button.label,
                    button.pin,
                    digitalRead(button.pin),
                    heldMs);
    }
  }
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(1200);

  for (auto &button : buttons) {
    setupButton(button);
  }

  Serial.println();
  Serial.println("TPOD_BUTTON_GPIO_DIAG");
  Serial.printf("Pins: MAIN=G%d A=G%d B=G%d, active-low with INPUT_PULLUP\n",
                BUTTON_PREV_PIN,
                BUTTON_NEXT_PIN,
                BUTTON_CLEAR_PIN);
  printLevels("BOOT");
}

void loop() {
  for (auto &button : buttons) {
    pollButton(button);
  }

  const unsigned long now = millis();
  if (now - lastHeartbeatAt >= kHeartbeatMs) {
    lastHeartbeatAt = now;
    printLevels("HEARTBEAT");
  }
}
