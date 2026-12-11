#pragma once

enum class LedMode { Chase, AllBlink, BandsBlink, BandsSteady, BandsFlash };

void setupLeds();
void showResetProgress(int ledsOn);
void setBands(bool valid, float temperatureC, float humidityPct);
void setLedMode(LedMode mode);
void startIdentify();
void handleLeds();
