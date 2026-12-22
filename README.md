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
- `ember.begin(claimCode, ssid, password)` — with explicit Wi-Fi credentials
- `ember.loop()` — maintain the connection (call in `loop()`)
- `ember.telemetry(key, value)` — sensor/state value (float or int)
- `ember.event(kind, detail)` — alert/event, delivered to Telegram/WhatsApp
- `ember.onCommand(handler)` — cloud command handler
- `ember.onConfig(handler)` — remote config handler
- `ember.setFirmwareVersion(version)` — report firmware version for OTA
- `ember.isConnected()` — connection status

## Examples

- `examples/BasicTelemetry` — minimal telemetry + event sketch
- `examples/PumpController` — water tank / pump controller with dry-run alert

## Status

This is the v0.1.0 MVP. The default endpoint is
`https://api.embersync.in/device/event`. MQTT/TLS, Wi-Fi provisioning,
OTA updates and command/config polling are on the roadmap.

## License

MIT
