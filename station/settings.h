#pragma once
#include <Arduino.h>

struct Settings {
  String wifiSsid;
  String wifiPassword;
  String hubHost;
  uint16_t hubPort = 1883;
  String name;
  String location;
  uint32_t intervalS = 60;
};

bool loadSettings(Settings &settings);
void saveSettings(const Settings &settings);
void eraseSettings();
