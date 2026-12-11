#include <Preferences.h>

Preferences prefs;

void setup() {
  Serial.begin(115200);
  delay(500);

  prefs.begin("test", false);
  String text = prefs.getString("text", "");

  if (text.isEmpty()) {
    prefs.putString("text", "hello from flash");
    Serial.println("Nothing stored: text written, restarting in 2 s");
    prefs.end();
    delay(2000);
    ESP.restart();
  }

  Serial.print("Read back after restart: ");
  Serial.println(text);
}

void loop() {
  if (Serial.available() && Serial.read() == 'c') {
    prefs.clear();
    Serial.println("Erased, restarting");
    prefs.end();
    ESP.restart();
  }
}
