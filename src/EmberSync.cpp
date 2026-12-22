#include "EmberSync.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

EmberSync::EmberSync()
    : _ssid("Wokwi-GUEST"),
      _password(""),
      _firmwareVersion("0.1.0"),
      _bridgeUrl("https://api.embersync.in/device/event") {}

bool EmberSync::begin(const char* claimCode) {
  return begin(claimCode, _ssid.c_str(), _password.c_str());
}

bool EmberSync::begin(const char* claimCode, const char* ssid, const char* password) {
  _claimCode = claimCode ? claimCode : "";
  _ssid = ssid ? ssid : "";
  _password = password ? password : "";
  Serial.println("[EmberSync] begin");
  bool ok = connectWiFi();
  if (ok && !_onlineSent) {
    _onlineSent = event("online", "Device connect ho gaya");
  }
  return ok;
}

void EmberSync::loop() {
  if (WiFi.status() != WL_CONNECTED && millis() - _lastReconnectAt > 10000) {
    _lastReconnectAt = millis();
    connectWiFi();
  }
  // MVP: command/config polling production backend ke saath aayega.
  // Handlers abhi register ho jate hain taaki user API stable rahe.
}

bool EmberSync::isConnected() const {
  return WiFi.status() == WL_CONNECTED;
}

bool EmberSync::telemetry(const char* key, float value) {
  Serial.print("[EmberSync telemetry] ");
  Serial.print(key);
  Serial.print(" = ");
  Serial.println(value);
  String body = String("{\"claim\":\"") + jsonEscape(_claimCode) +
                "\",\"kind\":\"telemetry\",\"detail\":\"" +
                jsonEscape(String(key) + "=" + String(value, 2)) + "\"}";
  // Telemetry abhi bridge par nahi bhejte (spam rokne ke liye), sirf Serial.
  (void)body;
  return isConnected();
}

bool EmberSync::telemetry(const char* key, int value) {
  return telemetry(key, (float)value);
}

bool EmberSync::event(const char* kind, const char* detail) {
  Serial.print("[EmberSync event] ");
  Serial.print(kind);
  Serial.print(": ");
  Serial.println(detail);
  if (!isConnected()) return false;
  String body = String("{\"claim\":\"") + jsonEscape(_claimCode) +
                "\",\"kind\":\"" + jsonEscape(kind) +
                "\",\"detail\":\"" + jsonEscape(detail) + "\"}";
  return postJson(body);
}

void EmberSync::onCommand(CommandHandler handler) { _commandHandler = handler; }
void EmberSync::onConfig(ConfigHandler handler) { _configHandler = handler; }
void EmberSync::setFirmwareVersion(const char* version) { _firmwareVersion = version ? version : ""; }
void EmberSync::setBridgeUrl(const char* url) { _bridgeUrl = url ? url : ""; }

bool EmberSync::connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return true;
  Serial.print("[EmberSync] WiFi connect: ");
  Serial.println(_ssid);
  if (_ssid == "Wokwi-GUEST") {
    WiFi.begin(_ssid.c_str(), _password.c_str(), 6);
  } else {
    WiFi.begin(_ssid.c_str(), _password.c_str());
  }
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();
  Serial.println(WiFi.status() == WL_CONNECTED ? "[EmberSync] WiFi connected" : "[EmberSync] WiFi failed");
  return WiFi.status() == WL_CONNECTED;
}

bool EmberSync::postJson(const String& body) {
  WiFiClientSecure client;
  client.setInsecure();  // MVP demo only; production me certificate pinning/CA hoga
  HTTPClient http;
  if (!http.begin(client, _bridgeUrl)) return false;
  http.addHeader("Content-Type", "application/json");
  int status = http.POST(body);
  Serial.print("[EmberSync] Bridge response: ");
  Serial.println(status);
  http.end();
  return status >= 200 && status < 300;
}

String EmberSync::jsonEscape(const String& value) {
  String out;
  for (size_t i = 0; i < value.length(); i++) {
    char c = value[i];
    if (c == '"' || c == '\\') out += '\\';
    if (c == '\n') { out += "\\n"; continue; }
    out += c;
  }
  return out;
}
