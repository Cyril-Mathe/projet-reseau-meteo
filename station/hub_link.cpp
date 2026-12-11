#include "hub_link.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

const char *PROTOCOL_VERSION = "1.0";
const uint16_t KEEPALIVE_S = 15;
const unsigned long RECONNECT_INTERVAL_MS = 5000;
const unsigned long REQUEST_INTERVAL_MS = 30000;
const char *OFFLINE_MESSAGE = "{\"state\":\"offline\"}";
const char *ONLINE_MESSAGE = "{\"state\":\"online\"}";

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
Settings *linkSettings;
String clientId;
String topicBase;

Admission admission = Admission::Pending;
bool decisionReceived = false;
unsigned long lastConnectAttemptMs = 0;
unsigned long lastRequestMs = 0;
bool identifyOrdered = false;
bool resetOrdered = false;
bool intervalChanged = false;

String topic(const char *name) {
  return topicBase + name;
}

bool isValidLabelField(JsonVariant value) {
  if (!value.is<const char *>()) {
    return false;
  }
  size_t length = strlen(value.as<const char *>());
  return length >= 1 && length <= 32;
}

void publishRequest() {
  JsonDocument doc;
  doc["protocol"] = PROTOCOL_VERSION;
  doc["name"] = linkSettings->name;
  doc["location"] = linkSettings->location;
  char payload[200];
  serializeJson(doc, payload, sizeof payload);
  mqtt.publish(topic("request").c_str(), payload);
  lastRequestMs = millis();
  Serial.printf("Request sent: %s\n", payload);
}

void applyAdmission(JsonDocument &doc) {
  if (doc.size() != 1 || !doc["status"].is<const char *>()) {
    Serial.println("Admission ignored: not conform");
    return;
  }
  String status = doc["status"].as<String>();
  if (status == "accepted") {
    admission = Admission::Accepted;
  } else if (status == "refused") {
    admission = Admission::Refused;
  } else if (status == "suspended") {
    admission = Admission::Suspended;
  } else if (status == "deleted") {
    admission = Admission::Pending;
    decisionReceived = false;
    Serial.println("Admission: deleted, asking again");
    publishRequest();
    return;
  } else {
    Serial.println("Admission ignored: unknown status");
    return;
  }
  decisionReceived = true;
  Serial.printf("Admission: %s\n", status.c_str());
}

void applyConfig(JsonDocument &doc) {
  JsonVariant interval = doc["interval_s"];
  bool conform = doc.size() == 3 && isValidLabelField(doc["name"]) && isValidLabelField(doc["location"]) &&
                 interval.is<int>() && interval.as<int>() >= 5 && interval.as<int>() <= 3600;
  if (!conform) {
    Serial.println("Config ignored: not conform");
    return;
  }
  linkSettings->name = doc["name"].as<String>();
  linkSettings->location = doc["location"].as<String>();
  uint32_t newIntervalS = interval.as<int>();
  if (newIntervalS != linkSettings->intervalS) {
    intervalChanged = true;
  }
  linkSettings->intervalS = newIntervalS;
  saveSettings(*linkSettings);
  Serial.printf("Config applied: %s, %s, %u s\n", linkSettings->name.c_str(),
                linkSettings->location.c_str(), linkSettings->intervalS);
}

void applyCommand(JsonDocument &doc) {
  if (doc.size() != 1 || !doc["command"].is<const char *>()) {
    Serial.println("Command ignored: not conform");
    return;
  }
  String command = doc["command"].as<String>();
  Serial.printf("Command: %s\n", command.c_str());
  if (command == "identify") {
    identifyOrdered = true;
  } else if (command == "reset") {
    resetOrdered = true;
  }
}

void onMessage(char *topicName, byte *payload, unsigned int length) {
  // An empty retained message only clears the broker, it is not an order.
  if (length == 0) {
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, payload, length) != DeserializationError::Ok || !doc.is<JsonObject>()) {
    Serial.printf("Ignored, not a JSON object on %s\n", topicName);
    return;
  }
  String name = String(topicName).substring(topicBase.length());
  if (name == "admission") {
    applyAdmission(doc);
  } else if (name == "config") {
    applyConfig(doc);
  } else if (name == "command") {
    applyCommand(doc);
  }
}

void connectToHub() {
  lastConnectAttemptMs = millis();
  Serial.printf("Connecting to MQTT broker %s:%u\n", linkSettings->hubHost.c_str(), linkSettings->hubPort);
  bool connected = mqtt.connect(clientId.c_str(), nullptr, nullptr,
                                topic("availability").c_str(), 0, true, OFFLINE_MESSAGE, true);
  if (!connected) {
    Serial.printf("MQTT connection failed (state %d)\n", mqtt.state());
    return;
  }
  Serial.println("MQTT connected");
  // This order makes the broker replay the config before the decision.
  mqtt.subscribe(topic("config").c_str(), 1);
  mqtt.subscribe(topic("admission").c_str(), 1);
  mqtt.subscribe(topic("command").c_str(), 1);
  mqtt.publish(topic("availability").c_str(), ONLINE_MESSAGE, true);
  admission = Admission::Pending;
  decisionReceived = false;
  publishRequest();
}

void setupHubLink(const String &stationId, Settings &settings) {
  linkSettings = &settings;
  clientId = stationId;
  topicBase = "weather/stations/" + stationId + "/";
  mqtt.setServer(settings.hubHost.c_str(), settings.hubPort);
  mqtt.setKeepAlive(KEEPALIVE_S);
  mqtt.setCallback(onMessage);
}

void handleHubLink() {
  if (!mqtt.connected()) {
    if (WiFi.status() == WL_CONNECTED && millis() - lastConnectAttemptMs >= RECONNECT_INTERVAL_MS) {
      connectToHub();
    }
    return;
  }
  mqtt.loop();
  if (!decisionReceived && millis() - lastRequestMs >= REQUEST_INTERVAL_MS) {
    publishRequest();
  }
}

bool isHubConnected() {
  return mqtt.connected();
}

Admission currentAdmission() {
  return admission;
}

bool takeIdentifyOrder() {
  bool ordered = identifyOrdered;
  identifyOrdered = false;
  return ordered;
}

bool takeResetOrder() {
  bool ordered = resetOrdered;
  resetOrdered = false;
  return ordered;
}

void announceOfflineAndDisconnect() {
  if (mqtt.connected()) {
    mqtt.publish(topic("availability").c_str(), OFFLINE_MESSAGE, true);
    mqtt.disconnect();
  }
}

bool takeIntervalChange() {
  bool changed = intervalChanged;
  intervalChanged = false;
  return changed;
}

void publishMeasurement(const Reading &reading, const String &timestamp) {
  JsonDocument doc;
  // Written as text with one decimal so 21.4 never becomes 21.399999.
  doc["temperature_c"] = serialized(String(reading.temperatureC, 1));
  doc["humidity_pct"] = serialized(String(reading.humidityPct, 1));
  doc["timestamp"] = timestamp;
  char payload[200];
  serializeJson(doc, payload, sizeof payload);
  mqtt.publish(topic("measurements").c_str(), payload);
  Serial.printf("Measurement sent: %s\n", payload);
}
