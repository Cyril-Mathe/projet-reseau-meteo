#include "button.h"
#include <Arduino.h>
#include "pins.h"
#include "leds.h"
#include "settings.h"

const unsigned long DEBOUNCE_MS = 50;
const unsigned long SHORT_PRESS_MAX_MS = 1000;
const unsigned long RESET_HOLD_MS = 5000;

int lastReading = HIGH;
unsigned long lastChangeMs = 0;
bool buttonDown = false;
unsigned long pressStartMs = 0;
bool waitForRelease = false;

void factoryReset() {
  Serial.println("Factory reset: erasing settings and restarting");
  eraseSettings();
  ESP.restart();
}

void setupButton() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  // Still held from the reset that just happened: must not start a second one.
  waitForRelease = (digitalRead(BUTTON_PIN) == LOW);
}

bool handleButton() {
  unsigned long now = millis();
  int reading = digitalRead(BUTTON_PIN);

  if (reading != lastReading) {
    lastReading = reading;
    lastChangeMs = now;
  }
  if (now - lastChangeMs < DEBOUNCE_MS) {
    return false;
  }

  bool pressed = (reading == LOW);

  if (waitForRelease) {
    if (!pressed) {
      waitForRelease = false;
    }
    return false;
  }

  if (pressed && !buttonDown) {
    buttonDown = true;
    pressStartMs = now;
  }

  if (!pressed && buttonDown) {
    buttonDown = false;
    turnOffAllLeds();
    return now - pressStartMs < SHORT_PRESS_MAX_MS;
  }

  if (buttonDown) {
    unsigned long heldMs = now - pressStartMs;
    showResetProgress(heldMs * 6 / RESET_HOLD_MS);
    if (heldMs >= RESET_HOLD_MS) {
      factoryReset();
    }
  }
  return false;
}
