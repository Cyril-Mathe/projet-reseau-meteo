#pragma once
#include <Arduino.h>

void startClock(const String &hubHost);
bool hasTime();
String currentTimestamp();
