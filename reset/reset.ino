#include <Preferences.h>

// BOOT button of the board until the real button is wired, then 13.
const int BUTTON_PIN = 0;
const int LED_PINS[] = {32, 33, 25, 26, 27, 14};
const int LED_COUNT = 6;
const unsigned long DEBOUNCE_MS = 50;
const unsigned long RESET_HOLD_MS = 5000;

int lastReading = HIGH;
unsigned long lastChangeMs = 0;
bool buttonDown = false;
unsigned long pressStartMs = 0;
bool waitForRelease = false;

void showResetWarning(unsigned long heldMs) {
  int ledsOn = heldMs * LED_COUNT / RESET_HOLD_MS;
  for (int i = 0; i < LED_COUNT; i++) {
    digitalWrite(LED_PINS[i], i < ledsOn ? HIGH : LOW);
  }
}

void factoryReset() {
  Serial.println("Factory reset: erasing memory and restarting");
  Preferences prefs;
  prefs.begin("station", false);
  prefs.clear();
  prefs.end();
  ESP.restart();
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  // Still held from the reset that just happened: must not start a second one.
  waitForRelease = (digitalRead(BUTTON_PIN) == LOW);
  for (int i = 0; i < LED_COUNT; i++) {
    pinMode(LED_PINS[i], OUTPUT);
  }
  Serial.println("Hold the button 5 s to reset, release before to cancel");
}

void loop() {
  unsigned long now = millis();
  int reading = digitalRead(BUTTON_PIN);

  if (reading != lastReading) {
    lastReading = reading;
    lastChangeMs = now;
  }
  if (now - lastChangeMs < DEBOUNCE_MS) {
    return;
  }

  bool pressed = (reading == LOW);

  if (waitForRelease) {
    if (!pressed) {
      waitForRelease = false;
    }
    return;
  }

  if (pressed && !buttonDown) {
    buttonDown = true;
    pressStartMs = now;
  }

  if (!pressed && buttonDown) {
    buttonDown = false;
    showResetWarning(0);
    Serial.println(now - pressStartMs < 1000 ? "Short press" : "Reset cancelled");
  }

  if (buttonDown) {
    unsigned long heldMs = now - pressStartMs;
    showResetWarning(heldMs);
    if (heldMs >= RESET_HOLD_MS) {
      factoryReset();
    }
  }
}
