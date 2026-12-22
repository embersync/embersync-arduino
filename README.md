# EmberSync Arduino Library

Connect your ESP32 to EmberSync Cloud and get device alerts on Telegram
and WhatsApp, with plain-language AI diagnosis.

## Quick start

1. Open [@Embersyncbot](https://t.me/Embersyncbot) on Telegram and send
   `/start` to get a claim code.
2. Install this library in the Arduino IDE (Sketch → Include Library →
   Add .ZIP Library, or clone this repo into your libraries folder).
3. Use the claim code in your sketch:

```cpp
#include <EmberSync.h>

EmberSync ember;

void setup() {
  Serial.begin(115200);
  ember.begin("EMBER-123456");  // claim code from Telegram /start
}

void loop() {
  ember.loop();
  ember.telemetry("temperature", 24.5);
  delay(5000);
}
```

Send an alert from your device:

```cpp
ember.event("dry_run", "Pump is running but tank level is not rising");
```

## API

- `ember.begin(claimCode)` — Wi-Fi + cloud setup
- `ember.begin(claimCode)` — Wi-Fi is controlled by your sketch; connect with `WiFi.begin(...)` yourself. EmberSync never chooses a network.
- `ember.begin(claimCode, ssid, password)` — optional convenience using your own credentials
- `ember.loop()` — maintain the connection (call in `loop()`)
- `ember.telemetry(key, value)` — sensor/state value (float or int)
- `ember.event(kind, detail)` — alert/event, delivered to Telegram/WhatsApp
- `ember.onCommand(handler)` — cloud command handler
- `ember.onConfig(handler)` — remote config handler
- `ember.setFirmwareVersion(version)` — report firmware version for OTA
- `ember.enableOTA()` — check for firmware updates every 6 hours
- `ember.onBeforeOTA(handler)` — return `false` to block install (safety)
- `ember.checkForOTA()` — check/install now
- `ember.isConnected()` — connection status

## Examples

- `examples/BasicTelemetry` — minimal telemetry + event sketch
- `examples/PumpController` — water tank / pump controller with dry-run alert

## OTA updates

```cpp
ember.setFirmwareVersion("1.0.0");
ember.enableOTA();
ember.onBeforeOTA([]() {
  return !pumpOn;  // never update while the pump is running
});
```

The device checks `https://api.embersync.in/ota/check` for a newer
version, downloads the `.bin` over HTTPS, verifies the MD5 checksum
when provided, installs to the inactive flash partition and restarts.
Status events (`ota_start`, `ota_done`, `ota_failed`, `ota_deferred`)
are reported to EmberSync Cloud.

## Status

This is the v0.2.0 MVP. The default endpoint is
`https://api.embersync.in/device/event`. MQTT/TLS, Wi-Fi provisioning
and command/config polling are on the roadmap.

## License

MIT


## Board-independent transport

Wi-Fi and internet are controlled by your sketch. On ESP32/ESP8266 the
built-in transport is used automatically. On any other board, supply your
own HTTPS POST:

```cpp
ember.setTransport([](const String& url, const String& body) {
  // POST body (JSON) to url using your board's network stack
  return true;  // true on HTTP 2xx
});
ember.begin("EMBER-123456");
ember.event("dry_run", "Pump dry-run detected");
```
