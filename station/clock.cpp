#include "clock.h"
#include <time.h>

const time_t EARLIEST_VALID_TIME = 1767225600;

String ntpServer;
bool timeAnnounced = false;

void startClock(const String &hubHost) {
  // The hub comes first: WIFI_Events blocks NTP towards the Internet.
  ntpServer = hubHost;
  configTime(0, 0, ntpServer.c_str(), "pool.ntp.org");
}

bool hasTime() {
  bool synced = time(nullptr) >= EARLIEST_VALID_TIME;
  if (synced && !timeAnnounced) {
    timeAnnounced = true;
    Serial.printf("Time obtained: %s\n", currentTimestamp().c_str());
  }
  return synced;
}

String currentTimestamp() {
  time_t now = time(nullptr);
  char buffer[21];
  strftime(buffer, sizeof buffer, "%Y-%m-%dT%H:%M:%SZ", gmtime(&now));
  return String(buffer);
}
