#pragma once

void setupLeds();
void turnOffAllLeds();
void showResetProgress(int ledsOn);
void startIdentify();
void handleIdentify();
void showBands(bool valid, float temperatureC, float humidityPct);
