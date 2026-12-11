#pragma once

struct Reading {
  bool valid;
  float temperatureC;
  float humidityPct;
};

void setupSensor();
Reading readSensor();
