#include "portal.h"
#include <WiFi.h>
#include <WebServer.h>

WebServer server(80);
Settings formSettings;
String portalProblem;
bool restartRequested = false;
unsigned long restartAtMs = 0;

String escapeHtml(const String &text) {
  String escaped;
  for (char c : text) {
    if (c == '&') escaped += "&amp;";
    else if (c == '<') escaped += "&lt;";
    else if (c == '>') escaped += "&gt;";
    else if (c == '"') escaped += "&quot;";
    else escaped += c;
  }
  return escaped;
}

bool hasControlCharacter(const String &text) {
  for (char c : text) {
    if ((unsigned char)c < 0x20 || c == 0x7F) {
      return true;
    }
  }
  return false;
}

bool isValidLabel(const String &text) {
  return text.length() >= 1 && text.length() <= 32 && !hasControlCharacter(text);
}

bool parsePort(const String &text, uint16_t &port) {
  if (text.length() == 0 || text.length() > 5) {
    return false;
  }
  for (char c : text) {
    if (!isDigit(c)) {
      return false;
    }
  }
  long value = text.toInt();
  if (value < 1 || value > 65535) {
    return false;
  }
  port = value;
  return true;
}

String validateForm(Settings &settings, const String &portText) {
  if (settings.wifiSsid.length() == 0 || settings.wifiSsid.length() > 32) {
    return "Nom du Wi-Fi : de 1 à 32 caractères.";
  }
  if (settings.wifiPassword.length() < 8 || settings.wifiPassword.length() > 63) {
    return "Mot de passe du Wi-Fi : de 8 à 63 caractères.";
  }
  if (settings.hubHost.length() == 0 || settings.hubHost.indexOf(' ') >= 0) {
    return "Adresse du hub : obligatoire, sans espace (ex. 192.168.1.20).";
  }
  if (!parsePort(portText, settings.hubPort)) {
    return "Port : un nombre entre 1 et 65535 (souvent 1883).";
  }
  if (!isValidLabel(settings.name)) {
    return "Nom de la station : de 1 à 32 octets (un accent compte double).";
  }
  if (!isValidLabel(settings.location)) {
    return "Lieu : de 1 à 32 octets (un accent compte double).";
  }
  return "";
}

String textField(const char *label, const char *name, const String &value, const char *type) {
  return String("<label>") + label + "<input name=\"" + name + "\" type=\"" + type +
         "\" value=\"" + escapeHtml(value) + "\" required></label>";
}

String renderForm(const String &message) {
  String page =
    "<!DOCTYPE html><html lang=\"fr\"><head><meta charset=\"utf-8\">"
    "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
    "<title>Configuration de la station</title><style>"
    "body{font:16px system-ui,sans-serif;margin:0;padding:16px;max-width:420px;color:#1d1d1b;background:#fafaf7}"
    "h1{font-size:20px;margin:0 0 16px}"
    "label{display:block;margin-bottom:12px;font-size:14px}"
    "input{display:block;width:100%;box-sizing:border-box;margin-top:4px;padding:10px;font-size:16px;"
    "border:1px solid #8a8a85;border-radius:4px;background:#fff}"
    "button{width:100%;padding:12px;font-size:16px;border:0;border-radius:4px;background:#1d1d1b;color:#fff}"
    ".problem{padding:10px;margin-bottom:16px;border-left:4px solid #b3261e;background:#fbeceb}"
    "</style></head><body><h1>Configuration de la station</h1>";
  if (message.length() > 0) {
    page += "<p class=\"problem\">" + escapeHtml(message) + "</p>";
  }
  page += "<form method=\"post\" action=\"/save\">";
  page += textField("Nom du Wi-Fi", "ssid", formSettings.wifiSsid, "text");
  page += textField("Mot de passe du Wi-Fi", "password", formSettings.wifiPassword, "password");
  page += textField("Adresse du hub", "hubHost", formSettings.hubHost, "text");
  page += textField("Port du hub", "hubPort", String(formSettings.hubPort), "number");
  page += textField("Nom de la station", "name", formSettings.name, "text");
  page += textField("Lieu", "location", formSettings.location, "text");
  page += "<button type=\"submit\">Enregistrer et redémarrer</button></form></body></html>";
  return page;
}

void handleRoot() {
  server.send(200, "text/html; charset=utf-8", renderForm(portalProblem));
}

void handleSave() {
  formSettings.wifiSsid = server.arg("ssid");
  formSettings.wifiPassword = server.arg("password");
  formSettings.hubHost = server.arg("hubHost");
  formSettings.name = server.arg("name");
  formSettings.location = server.arg("location");
  formSettings.hubHost.trim();

  String error = validateForm(formSettings, server.arg("hubPort"));
  if (error.length() > 0) {
    Serial.println("Form refused: " + error);
    server.send(400, "text/html; charset=utf-8", renderForm(error));
    return;
  }

  saveSettings(formSettings);
  Serial.println("Settings saved, restarting");
  server.send(200, "text/html; charset=utf-8",
              "<!DOCTYPE html><html lang=\"fr\"><head><meta charset=\"utf-8\">"
              "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\"></head>"
              "<body style=\"font:16px system-ui,sans-serif;padding:16px\">"
              "<p>Enregistré. La station redémarre et rejoint le Wi-Fi.</p></body></html>");
  // Restarting right away would cut the response before the phone receives it.
  restartRequested = true;
  restartAtMs = millis() + 1000;
}

void startPortal(const String &accessPointName, const Settings &knownSettings, const String &problem) {
  formSettings = knownSettings;
  portalProblem = problem;
  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(accessPointName.c_str());
  server.on("/", HTTP_GET, handleRoot);
  server.on("/save", HTTP_POST, handleSave);
  server.onNotFound(handleRoot);
  server.begin();
  Serial.printf("Access point %s open, page at http://%s\n",
                accessPointName.c_str(), WiFi.softAPIP().toString().c_str());
}

void handlePortal() {
  server.handleClient();
  if (restartRequested && (long)(millis() - restartAtMs) >= 0) {
    ESP.restart();
  }
}
