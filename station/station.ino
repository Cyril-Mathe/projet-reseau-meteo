#include <WiFi.h>
#include "settings.h"
#include "station_id.h"
#include "leds.h"
#include "button.h"
#include "portal.h"
#include "hub_link.h"
#include "sensor.h"
#include "clock.h"

const unsigned long WIFI_TIMEOUT_MS = 20000;
const unsigned long HUB_TIMEOUT_MS = 3000;
const unsigned long PORTAL_TIMEOUT_MS = 180000;
const unsigned long RECONNECT_INTERVAL_MS = 5000;

enum class StationState { Portal, ConnectingWifi, Connected };

StationState state;
Settings settings;
bool hasSettings = false;
String stationId;
unsigned long stateStartMs = 0;
unsigned long lastReconnectMs = 0;
unsigned long lastScheduledMeasureMs = 0;

void enterState(StationState newState) {
  state = newState;
  stateStartMs = millis();
}

void openPortal(const String &problem) {
  startPortal("station-" + stationId.substring(6), settings, problem);
  enterState(StationState::Portal);
}

void startWifi() {
  Serial.printf("Joining Wi-Fi %s\n", settings.wifiSsid.c_str());
  WiFi.mode(WIFI_STA);
  WiFi.begin(settings.wifiSsid.c_str(), settings.wifiPassword.c_str());
  enterState(StationState::ConnectingWifi);
}

bool isHubReachable() {
  WiFiClient client;
  bool reachable = client.connect(settings.hubHost.c_str(), settings.hubPort, HUB_TIMEOUT_MS);
  client.stop();
  return reachable;
}

void handleConnectingWifi() {
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("Wi-Fi joined, IP %s\n", WiFi.localIP().toString().c_str());
    if (isHubReachable()) {
      Serial.printf("Hub %s:%u reachable\n", settings.hubHost.c_str(), settings.hubPort);
      startClock(settings.hubHost);
      setupHubLink(stationId, settings);
      enterState(StationState::Connected);
    } else {
      Serial.println("Hub unreachable, opening the configuration page");
      openPortal("Le hub " + settings.hubHost + ":" + settings.hubPort +
                 " ne répond pas. Vérifiez son adresse et son port.");
    }
    return;
  }
  if (millis() - stateStartMs >= WIFI_TIMEOUT_MS) {
    Serial.println("Wi-Fi not joined, opening the configuration page");
    openPortal("Impossible de rejoindre le Wi-Fi « " + settings.wifiSsid +
               " ». Vérifiez son nom et son mot de passe.");
  }
}

void handlePortalState() {
  handlePortal();
  // With known settings, the problem may be temporary (hub restarting): try again later.
  if (hasSettings && millis() - stateStartMs >= PORTAL_TIMEOUT_MS) {
    Serial.println("Nobody used the configuration page, restarting to try again");
    ESP.restart();
  }
}

void handleConnected() {
  if (WiFi.status() == WL_CONNECTED) {
    handleHubLink();
    return;
  }
  if (millis() - lastReconnectMs >= RECONNECT_INTERVAL_MS) {
    lastReconnectMs = millis();
    Serial.println("Wi-Fi lost, reconnecting");
    WiFi.reconnect();
  }
}

void measure() {
  Reading reading = readSensor();
  setBands(reading.valid, reading.temperatureC, reading.humidityPct);
  if (!reading.valid) {
    Serial.println("Sensor reading failed, nothing shown or sent");
    return;
  }
  Serial.printf("Reading: %.1f C, %.1f %%\n", reading.temperatureC, reading.humidityPct);
  bool canPublish = state == StationState::Connected && isHubConnected() &&
                    currentAdmission() == Admission::Accepted && hasTime();
  if (canPublish) {
    publishMeasurement(reading, currentTimestamp());
  }
}

void handleScheduledMeasure() {
  unsigned long now = millis();
  if (takeIntervalChange()) {
    lastScheduledMeasureMs = now;
  }
  if (now - lastScheduledMeasureMs >= settings.intervalS * 1000UL) {
    lastScheduledMeasureMs = now;
    measure();
  }
}

LedMode ledModeForState() {
  if (state == StationState::Portal) {
    return LedMode::Chase;
  }
  if (state == StationState::ConnectingWifi || !isHubConnected()) {
    return LedMode::AllBlink;
  }
  switch (currentAdmission()) {
    case Admission::Accepted:
      return LedMode::BandsSteady;
    case Admission::Pending:
      return LedMode::BandsBlink;
    default:
      return LedMode::BandsFlash;
  }
}

void updateLeds() {
  // While the button is held, the LEDs show the reset progress instead.
  if (isButtonDown()) {
    return;
  }
  setLedMode(ledModeForState());
  handleLeds();
}

void runSelfTests();

void factoryReset() {
  Serial.println("Factory reset: erasing settings and restarting");
  announceOfflineAndDisconnect();
  eraseSettings();
  ESP.restart();
}

void setup() {
  Serial.begin(115200);
  setupLeds();
  setupButton();
  setupSensor();
#ifdef SELF_TEST
  runSelfTests();
  while (true) {
  }
#endif
  stationId = readStationId();
  Serial.printf("Station %s\n", stationId.c_str());

  hasSettings = loadSettings(settings);
  if (hasSettings) {
    startWifi();
  } else {
    Serial.println("No settings stored");
    openPortal("");
  }
  measure();
}

void loop() {
  ButtonEvent buttonEvent = handleButton();
  if (buttonEvent == ButtonEvent::ShortPress) {
    Serial.println("Short press: measuring now");
    measure();
  }
  if (buttonEvent == ButtonEvent::ResetHold || takeResetOrder()) {
    factoryReset();
  }
  if (takeIdentifyOrder()) {
    startIdentify();
  }
  updateLeds();
  handleScheduledMeasure();

  switch (state) {
    case StationState::Portal:
      handlePortalState();
      break;
    case StationState::ConnectingWifi:
      handleConnectingWifi();
      break;
    case StationState::Connected:
      handleConnected();
      break;
  }
}
