const int LED_PINS[] = {32, 33, 25, 26, 27, 14};
const char *LED_NAMES[] = {"temp blue", "temp green", "temp red",
                           "hum blue", "hum green", "hum red"};
const int LED_COUNT = 6;
const int BUTTON_PIN = 13;
const unsigned long STEP_MS = 1000;

int current = 0;
unsigned long lastStep = 0;
int lastButton = HIGH;

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < LED_COUNT; i++) {
    pinMode(LED_PINS[i], OUTPUT);
  }
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  Serial.println("Wiring check started");
}

void loop() {
  unsigned long now = millis();
  if (now - lastStep >= STEP_MS) {
    lastStep = now;
    for (int i = 0; i < LED_COUNT; i++) {
      digitalWrite(LED_PINS[i], i == current ? HIGH : LOW);
    }
    Serial.printf("LED %s (GPIO %d)\n", LED_NAMES[current], LED_PINS[current]);
    current = (current + 1) % LED_COUNT;
  }

  int button = digitalRead(BUTTON_PIN);
  if (button != lastButton) {
    lastButton = button;
    Serial.println(button == LOW ? "Button pressed" : "Button released");
  }
}
