#pragma once
#include <Arduino.h>
#include "settings.h"

void startPortal(const String &accessPointName, const Settings &knownSettings, const String &problem);
void handlePortal();
