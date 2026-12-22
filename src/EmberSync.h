#pragma once

#include <Arduino.h>
#include <functional>

class EmberSync {
public:
  using CommandHandler = std::function<void(const String& command, const String& payload)>;
  using ConfigHandler = std::function<void(const String& key, const String& value)>;
  using BeforeOTAHandler = std::function<bool()>;
  // Board-independent transport: user supplies HTTPS POST.
  // Return true on HTTP 2xx. If not set, built-in ESP32/ESP8266 transport is used.
  using TransportHandler = std::function<bool(const String& url, const String& jsonBody)>;
  void setTransport(TransportHandler handler);

  EmberSync();

  // Wi-Fi is controlled by the user sketch, not by EmberSync.
  // Connect Wi-Fi yourself, then call begin(claimCode):
  //   WiFi.begin("YourSSID", "YourPassword");
  //   ember.begin("EMBER-123456");
  bool begin(const char* claimCode);
  // Optional convenience: let EmberSync connect with YOUR credentials.
  bool begin(const char* claimCode, const char* ssid, const char* password);

  void loop();
  bool isConnected() const;

  bool telemetry(const char* key, float value);
  bool telemetry(const char* key, int value);
  bool telemetry(const char* key, double value);
  bool event(const char* kind, const char* detail = "");

  void onCommand(CommandHandler handler);
  void onConfig(ConfigHandler handler);
  void setFirmwareVersion(const char* version);
  void setBridgeUrl(const char* url);

  // OTA: enable periodic update checks (default every 6 hours).
  // onBeforeOTA must return true to allow install (e.g. pump is off).
  void enableOTA(unsigned long checkIntervalMs = 6UL * 60UL * 60UL * 1000UL);
  void onBeforeOTA(BeforeOTAHandler handler);
  bool checkForOTA();  // check now; installs + restarts if update allowed

private:
  String _claimCode;
  String _ssid;
  String _password;
  String _firmwareVersion;
  String _bridgeUrl;
  CommandHandler _commandHandler;
  ConfigHandler _configHandler;
  BeforeOTAHandler _beforeOTAHandler;
  TransportHandler _transportHandler;
  bool _otaEnabled = false;
  unsigned long _otaIntervalMs = 21600000UL;
  unsigned long _lastOTACheckAt = 0;
  unsigned long _lastReconnectAt = 0;
  bool _onlineSent = false;

  bool connectWiFi();
  bool postJson(const String& body);
  bool installOTA(const String& url, const String& md5);
  static String jsonField(const String& json, const char* key);
  static int compareVersions(const String& a, const String& b);
  static String jsonEscape(const String& value);
};
