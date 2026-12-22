#include "EmberSync.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Update.h>

EmberSync::EmberSync()
    : _ssid(""),
      _password(""),
      _firmwareVersion("0.2.1"),
      _bridgeUrl("https://api.embersync.in/device/event") {}

bool EmberSync::begin(const char* claimCode) {
  // Wi-Fi is controlled by the user sketch. EmberSync never chooses a
  // network: connect Wi-Fi yourself (WiFi.begin(...)) before or after
  // this call; events are sent once WiFi.status() == WL_CONNECTED.
  _claimCode = claimCode ? claimCode : "";
  _ssid = ""; _password = "";
  Serial.println("[EmberSync] begin (Wi-Fi managed by user)");
  if (isConnected() && !_onlineSent) {
    _onlineSent = event("online", "Device connect ho gaya");
  }
  return true;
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
  // Only reconnect when the user explicitly gave credentials via
  // begin(claim, ssid, password). Otherwise Wi-Fi is fully user-managed.
  if (_ssid.length() > 0 && WiFi.status() != WL_CONNECTED &&
      millis() - _lastReconnectAt > 10000) {
    _lastReconnectAt = millis();
    connectWiFi();
  }
  if (isConnected() && !_onlineSent && _claimCode.length() > 0) {
    _onlineSent = event("online", "Device connect ho gaya");
  }
  if (_otaEnabled && isConnected() &&
      (_lastOTACheckAt == 0 || millis() - _lastOTACheckAt > _otaIntervalMs)) {
    _lastOTACheckAt = millis();
    checkForOTA();
  }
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
  WiFi.begin(_ssid.c_str(), _password.c_str());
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

void EmberSync::enableOTA(unsigned long checkIntervalMs) {
  _otaEnabled = true;
  _otaIntervalMs = checkIntervalMs;
}
void EmberSync::onBeforeOTA(BeforeOTAHandler handler) { _beforeOTAHandler = handler; }

bool EmberSync::checkForOTA() {
  if (!isConnected()) return false;
  WiFiClientSecure client;
  client.setInsecure();  // MVP; production needs CA validation
  HTTPClient http;
  String url = "https://api.embersync.in/ota/check?version=" + _firmwareVersion;
  if (!http.begin(client, url)) return false;
  int status = http.GET();
  if (status != 200) { http.end(); return false; }
  String body = http.getString();
  http.end();
  String version = jsonField(body, "version");
  String binUrl = jsonField(body, "url");
  String md5 = jsonField(body, "md5");
  if (version.length() == 0 || binUrl.length() == 0) return false;
  if (compareVersions(version, _firmwareVersion) <= 0) {
    Serial.println("[EmberSync OTA] up to date");
    return false;
  }
  Serial.print("[EmberSync OTA] update available: ");
  Serial.println(version);
  if (_beforeOTAHandler && !_beforeOTAHandler()) {
    Serial.println("[EmberSync OTA] blocked by onBeforeOTA");
    event("ota_deferred", version.c_str());
    return false;
  }
  event("ota_start", version.c_str());
  return installOTA(binUrl, md5);
}

bool EmberSync::installOTA(const String& url, const String& md5) {
  WiFiClientSecure client;
  client.setInsecure();  // MVP; production needs CA validation
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if (!http.begin(client, url)) return false;
  int status = http.GET();
  if (status != 200) { http.end(); event("ota_failed", "download"); return false; }
  int len = http.getSize();
  if (len <= 0 || !Update.begin(len)) { http.end(); event("ota_failed", "begin"); return false; }
  if (md5.length() == 32) Update.setMD5(md5.c_str());
  size_t written = Update.writeStream(*http.getStreamPtr());
  http.end();
  if (written != (size_t)len || !Update.end(true)) {
    event("ota_failed", Update.errorString());
    return false;
  }
  event("ota_done", "restarting");
  delay(500);
  ESP.restart();
  return true;
}

String EmberSync::jsonField(const String& json, const char* key) {
  String pat = String("\"") + key + "\"";
  int i = json.indexOf(pat);
  if (i < 0) return "";
  i = json.indexOf(':', i + pat.length());
  if (i < 0) return "";
  i = json.indexOf('"', i);
  if (i < 0) return "";
  int j = json.indexOf('"', i + 1);
  if (j < 0) return "";
  return json.substring(i + 1, j);
}

int EmberSync::compareVersions(const String& a, const String& b) {
  int ai = 0, bi = 0;
  while (ai < (int)a.length() || bi < (int)b.length()) {
    int av = 0, bv = 0;
    while (ai < (int)a.length() && isDigit(a[ai])) av = av * 10 + (a[ai++] - '0');
    while (bi < (int)b.length() && isDigit(b[bi])) bv = bv * 10 + (b[bi++] - '0');
    if (av != bv) return av > bv ? 1 : -1;
    if (ai < (int)a.length() && a[ai] == '.') ai++;
    if (bi < (int)b.length() && b[bi] == '.') bi++;
  }
  return 0;
}
