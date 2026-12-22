#pragma once

#include <Arduino.h>
#include <functional>

class EmberSync {
public:
  using CommandHandler = std::function<void(const String& command, const String& payload)>;
  using ConfigHandler = std::function<void(const String& key, const String& value)>;

  EmberSync();

  // Demo/MVP: Wokwi-GUEST WiFi + temporary bridge.
  // Production me endpoint api.embersync.in hoga aur WiFi provisioning aayega.
  bool begin(const char* claimCode);
  bool begin(const char* claimCode, const char* ssid, const char* password);

  void loop();
  bool isConnected() const;

  bool telemetry(const char* key, float value);
  bool telemetry(const char* key, int value);
  bool event(const char* kind, const char* detail = "");

  void onCommand(CommandHandler handler);
  void onConfig(ConfigHandler handler);
  void setFirmwareVersion(const char* version);
  void setBridgeUrl(const char* url);

private:
  String _claimCode;
  String _ssid;
  String _password;
  String _firmwareVersion;
  String _bridgeUrl;
  CommandHandler _commandHandler;
  ConfigHandler _configHandler;
  unsigned long _lastReconnectAt = 0;
  bool _onlineSent = false;

  bool connectWiFi();
  bool postJson(const String& body);
  static String jsonEscape(const String& value);
};
