#pragma once
#include <Arduino.h>
#include "settings.h"

enum class Admission { Pending, Accepted, Refused, Suspended };

void setupHubLink(const String &stationId, Settings &settings);
void handleHubLink();
bool isHubConnected();
Admission currentAdmission();
bool takeIdentifyOrder();
bool takeResetOrder();
void announceOfflineAndDisconnect();
