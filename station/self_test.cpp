#ifdef SELF_TEST

#include <Arduino.h>
#include <Preferences.h>
#include "settings.h"
#include "hub_link.h"
#include "leds.h"

String validateForm(Settings &settings, const String &portText);
void onMessage(char *topicName, byte *payload, unsigned int length);
extern int temperatureBand;
extern int humidityBand;
extern bool bandsValid;

const char *TEST_STATION_ID = "000000000000";
const int BLUE = 0;
const int GREEN = 1;
const int RED = 2;

int passed = 0;
int failed = 0;

void check(const char *name, bool ok) {
  Serial.printf("%s %s\n", ok ? "PASS" : "FAIL", name);
  if (ok) {
    passed++;
  } else {
    failed++;
  }
}

void sendToStation(const char *topicName, const char *payload) {
  String fullTopic = String("weather/stations/") + TEST_STATION_ID + "/" + topicName;
  onMessage((char *)fullTopic.c_str(), (byte *)payload, strlen(payload));
}

void testBands() {
  Serial.println("-- Step 13: bands");
  setBands(true, 14.9, 39.9);
  check("14.9 C is blue", temperatureBand == BLUE);
  check("39.9 % is blue", humidityBand == BLUE);
  setBands(true, 15.0, 40.0);
  check("15.0 C is green", temperatureBand == GREEN);
  check("40.0 % is green", humidityBand == GREEN);
  setBands(true, 24.9, 59.9);
  check("24.9 C is green", temperatureBand == GREEN);
  check("59.9 % is green", humidityBand == GREEN);
  setBands(true, 25.0, 60.0);
  check("25.0 C is red", temperatureBand == RED);
  check("60.0 % is red", humidityBand == RED);
  setBands(false, NAN, NAN);
  check("failed reading shows no band", !bandsValid);
}

Settings validForm() {
  Settings form;
  form.wifiSsid = "WIFI_Events";
  form.wifiPassword = "password123";
  form.hubHost = "10.10.221.215";
  form.name = "Station";
  form.location = "Hetic";
  return form;
}

bool formRefused(Settings form, const char *portText) {
  return validateForm(form, portText).length() > 0;
}

void testForm() {
  Serial.println("-- Steps 5 and 18: form filled with anything");
  check("valid form accepted", !formRefused(validForm(), "1883"));
  Settings form = validForm();
  form.wifiSsid = "";
  check("empty Wi-Fi name refused", formRefused(form, "1883"));
  form = validForm();
  form.wifiPassword = "1234567";
  check("7 character password refused", formRefused(form, "1883"));
  form = validForm();
  form.hubHost = "";
  check("empty hub refused", formRefused(form, "1883"));
  form = validForm();
  form.hubHost = "10.10 .1.1";
  check("hub with a space refused", formRefused(form, "1883"));
  check("port abc refused", formRefused(validForm(), "abc"));
  check("port 0 refused", formRefused(validForm(), "0"));
  check("port 70000 refused", formRefused(validForm(), "70000"));
  check("empty port refused", formRefused(validForm(), ""));
  form = validForm();
  form.name = "a name much longer than thirty-two bytes";
  check("40 character name refused", formRefused(form, "1883"));
  form = validForm();
  form.location = "";
  check("empty location refused", formRefused(form, "1883"));
  form = validForm();
  form.name = "line\nbreak";
  check("control character refused", formRefused(form, "1883"));
}

void testAdmission() {
  Serial.println("-- Step 9: admission");
  sendToStation("admission", "{\"status\":\"accepted\"}");
  check("accepted", currentAdmission() == Admission::Accepted);
  sendToStation("admission", "{\"status\":\"suspended\"}");
  check("suspended", currentAdmission() == Admission::Suspended);
  sendToStation("admission", "{\"status\":\"accepted\"}");
  sendToStation("admission", "{\"status\":\"refused\"}");
  check("refused", currentAdmission() == Admission::Refused);
  sendToStation("admission", "{\"status\":\"deleted\"}");
  check("deleted goes back to pending", currentAdmission() == Admission::Pending);
  sendToStation("admission", "{\"status\":\"accepted\"}");
  sendToStation("admission", "");
  check("empty message changes nothing", currentAdmission() == Admission::Accepted);
  sendToStation("admission", "{\"status\":\"banana\"}");
  check("unknown status ignored", currentAdmission() == Admission::Accepted);
  sendToStation("admission", "{broken json");
  check("broken JSON ignored", currentAdmission() == Admission::Accepted);
  sendToStation("admission", "{\"status\":\"refused\",\"extra\":1}");
  check("extra field ignored", currentAdmission() == Admission::Accepted);
}

void testConfig(Settings &settings) {
  Serial.println("-- Step 10: config");
  sendToStation("config", "{\"name\":\"Renamed\",\"location\":\"Lab\",\"interval_s\":30}");
  check("name applied", settings.name == "Renamed");
  check("interval applied", settings.intervalS == 30);
  check("new interval restarts the wait", takeIntervalChange());
  Settings saved;
  loadSettings(saved);
  check("config kept in flash", saved.name == "Renamed" && saved.intervalS == 30);
  sendToStation("config", "{\"name\":\"X\",\"location\":\"Lab\",\"interval_s\":4}");
  check("interval 4 refused", settings.intervalS == 30);
  sendToStation("config", "{\"name\":\"X\",\"location\":\"Lab\",\"interval_s\":4000}");
  check("interval 4000 refused", settings.intervalS == 30);
  sendToStation("config", "{\"name\":\"\",\"location\":\"Lab\",\"interval_s\":60}");
  check("empty name refused", settings.name == "Renamed");
  sendToStation("config", "{\"name\":\"X\",\"interval_s\":60}");
  check("missing field refused", settings.name == "Renamed");
  sendToStation("config", "{\"name\":\"X\",\"location\":\"Lab\",\"interval_s\":\"60\"}");
  check("interval as text refused", settings.name == "Renamed");
}

void testCommands() {
  Serial.println("-- Step 16: commands");
  sendToStation("command", "{\"command\":\"identify\"}");
  check("identify received", takeIdentifyOrder());
  check("identify taken once", !takeIdentifyOrder());
  sendToStation("command", "{\"command\":\"reset\"}");
  check("reset received", takeResetOrder());
  sendToStation("command", "{\"command\":\"dance\"}");
  check("unknown command ignored", !takeIdentifyOrder() && !takeResetOrder());
}

void testPowerCutDuringSave() {
  Serial.println("-- Step 18: power cut while saving");
  Preferences prefs;
  prefs.begin("station", false);
  prefs.putBool("complete", false);
  prefs.putString("ssid", "half written");
  prefs.end();
  Settings afterCut;
  check("half saved settings are not used", !loadSettings(afterCut));
}

void runSelfTests() {
  Serial.println("Self tests started");
  Settings original;
  bool hadSettings = loadSettings(original);
  Settings testSettings = validForm();

  testBands();
  testForm();
  setupHubLink(TEST_STATION_ID, testSettings);
  testAdmission();
  testConfig(testSettings);
  testCommands();
  testPowerCutDuringSave();

  if (hadSettings) {
    saveSettings(original);
  } else {
    eraseSettings();
  }
  Serial.printf("Self tests done: %d passed, %d failed\n", passed, failed);
}

#endif
