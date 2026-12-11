#include "settings.h"
#include <Preferences.h>

const char *NAMESPACE = "station";

bool loadSettings(Settings &settings) {
  Preferences prefs;
  prefs.begin(NAMESPACE, true);
  bool complete = prefs.getBool("complete", false);
  if (complete) {
    settings.wifiSsid = prefs.getString("ssid");
    settings.wifiPassword = prefs.getString("password");
    settings.hubHost = prefs.getString("hubHost");
    settings.hubPort = prefs.getUShort("hubPort", 1883);
    settings.name = prefs.getString("name");
    settings.location = prefs.getString("location");
    settings.intervalS = prefs.getUInt("intervalS", 60);
  }
  prefs.end();
  return complete;
}

void saveSettings(const Settings &settings) {
  Preferences prefs;
  prefs.begin(NAMESPACE, false);
  // Cleared first and set last: a power cut in between leaves the station unconfigured, never half configured.
  prefs.putBool("complete", false);
  prefs.putString("ssid", settings.wifiSsid);
  prefs.putString("password", settings.wifiPassword);
  prefs.putString("hubHost", settings.hubHost);
  prefs.putUShort("hubPort", settings.hubPort);
  prefs.putString("name", settings.name);
  prefs.putString("location", settings.location);
  prefs.putUInt("intervalS", settings.intervalS);
  prefs.putBool("complete", true);
  prefs.end();
}

void eraseSettings() {
  Preferences prefs;
  prefs.begin(NAMESPACE, false);
  prefs.clear();
  prefs.end();
}
