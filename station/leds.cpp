#include "leds.h"
#include <Arduino.h>
#include "pins.h"

const int ALL_LED_PINS[6] = {
  TEMPERATURE_LED_PINS[0], TEMPERATURE_LED_PINS[1], TEMPERATURE_LED_PINS[2],
  HUMIDITY_LED_PINS[0], HUMIDITY_LED_PINS[1], HUMIDITY_LED_PINS[2],
};

void setupLeds() {
  for (int pin : ALL_LED_PINS) {
    pinMode(pin, OUTPUT);
  }
  turnOffAllLeds();
}

void turnOffAllLeds() {
  showResetProgress(0);
}

void showResetProgress(int ledsOn) {
  for (int i = 0; i < 6; i++) {
    digitalWrite(ALL_LED_PINS[i], i < ledsOn ? HIGH : LOW);
  }
}

const unsigned long IDENTIFY_DURATION_MS = 10000;
const unsigned long BLINK_HALF_PERIOD_MS = 250;

bool identifying = false;
unsigned long identifyStartMs = 0;

void startIdentify() {
  identifying = true;
  identifyStartMs = millis();
}

void handleIdentify() {
  if (!identifying) {
    return;
  }
  unsigned long elapsedMs = millis() - identifyStartMs;
  if (elapsedMs >= IDENTIFY_DURATION_MS) {
    identifying = false;
    turnOffAllLeds();
    return;
  }
  bool on = (elapsedMs / BLINK_HALF_PERIOD_MS) % 2 == 0;
  showResetProgress(on ? 6 : 0);
}
