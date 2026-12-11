#include "button.h"
#include <Arduino.h>
#include "pins.h"
#include "leds.h"

const unsigned long DEBOUNCE_MS = 50;
const unsigned long SHORT_PRESS_MAX_MS = 1000;
const unsigned long RESET_HOLD_MS = 5000;

int lastReading = HIGH;
unsigned long lastChangeMs = 0;
bool buttonDown = false;
unsigned long pressStartMs = 0;
bool waitForRelease = false;

void setupButton() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  // Still held from the reset that just happened: must not start a second one.
  waitForRelease = (digitalRead(BUTTON_PIN) == LOW);
}

ButtonEvent handleButton() {
  unsigned long now = millis();
  int reading = digitalRead(BUTTON_PIN);

  if (reading != lastReading) {
    lastReading = reading;
    lastChangeMs = now;
  }
  if (now - lastChangeMs < DEBOUNCE_MS) {
    return ButtonEvent::None;
  }

  bool pressed = (reading == LOW);

  if (waitForRelease) {
    if (!pressed) {
      waitForRelease = false;
    }
    return ButtonEvent::None;
  }

  if (pressed && !buttonDown) {
    buttonDown = true;
    pressStartMs = now;
  }

  if (!pressed && buttonDown) {
    buttonDown = false;
    return now - pressStartMs < SHORT_PRESS_MAX_MS ? ButtonEvent::ShortPress : ButtonEvent::None;
  }

  if (buttonDown) {
    unsigned long heldMs = now - pressStartMs;
    showResetProgress(heldMs * 6 / RESET_HOLD_MS);
    if (heldMs >= RESET_HOLD_MS) {
      return ButtonEvent::ResetHold;
    }
  }
  return ButtonEvent::None;
}

bool isButtonDown() {
  return buttonDown;
}
