#include "leds.h"
#include <Arduino.h>
#include "pins.h"

const int ALL_LED_PINS[6] = {
  TEMPERATURE_LED_PINS[0], TEMPERATURE_LED_PINS[1], TEMPERATURE_LED_PINS[2],
  HUMIDITY_LED_PINS[0], HUMIDITY_LED_PINS[1], HUMIDITY_LED_PINS[2],
};
const unsigned long IDENTIFY_DURATION_MS = 10000;
const unsigned long IDENTIFY_HALF_PERIOD_MS = 250;
const unsigned long CHASE_STEP_MS = 150;
const unsigned long CONNECTING_HALF_PERIOD_MS = 1000;
const unsigned long PENDING_HALF_PERIOD_MS = 500;
const unsigned long FLASH_PERIOD_MS = 2000;
const unsigned long FLASH_ON_MS = 100;

LedMode ledMode = LedMode::Chase;
bool bandsValid = false;
int temperatureBand = 0;
int humidityBand = 0;
bool identifying = false;
unsigned long identifyStartMs = 0;

void setupLeds() {
  for (int pin : ALL_LED_PINS) {
    pinMode(pin, OUTPUT);
  }
  showResetProgress(0);
}

void showResetProgress(int ledsOn) {
  for (int i = 0; i < 6; i++) {
    digitalWrite(ALL_LED_PINS[i], i < ledsOn ? HIGH : LOW);
  }
}

void showAll(bool on) {
  showResetProgress(on ? 6 : 0);
}

void showOnly(int index) {
  for (int i = 0; i < 6; i++) {
    digitalWrite(ALL_LED_PINS[i], i == index ? HIGH : LOW);
  }
}

void showBands(bool on) {
  for (int i = 0; i < 3; i++) {
    digitalWrite(TEMPERATURE_LED_PINS[i], on && bandsValid && i == temperatureBand ? HIGH : LOW);
    digitalWrite(HUMIDITY_LED_PINS[i], on && bandsValid && i == humidityBand ? HIGH : LOW);
  }
}

int bandOf(float value, float greenFrom, float redFrom) {
  if (value < greenFrom) return 0;
  if (value < redFrom) return 1;
  return 2;
}

void setBands(bool valid, float temperatureC, float humidityPct) {
  bandsValid = valid;
  temperatureBand = bandOf(temperatureC, 15, 25);
  humidityBand = bandOf(humidityPct, 40, 60);
}

void setLedMode(LedMode mode) {
  ledMode = mode;
}

void startIdentify() {
  identifying = true;
  identifyStartMs = millis();
}

void handleLeds() {
  unsigned long now = millis();

  if (identifying && now - identifyStartMs < IDENTIFY_DURATION_MS) {
    showAll((now / IDENTIFY_HALF_PERIOD_MS) % 2 == 0);
    return;
  }
  identifying = false;

  switch (ledMode) {
    case LedMode::Chase:
      showOnly((now / CHASE_STEP_MS) % 6);
      break;
    case LedMode::AllBlink:
      showAll((now / CONNECTING_HALF_PERIOD_MS) % 2 == 0);
      break;
    case LedMode::BandsBlink:
      showBands((now / PENDING_HALF_PERIOD_MS) % 2 == 0);
      break;
    case LedMode::BandsSteady:
      showBands(true);
      break;
    case LedMode::BandsFlash:
      showBands(now % FLASH_PERIOD_MS < FLASH_ON_MS);
      break;
  }
}
