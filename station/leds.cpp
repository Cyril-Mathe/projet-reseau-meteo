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
