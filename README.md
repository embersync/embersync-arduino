# EmberSync Arduino Library

ESP32 ko EmberSync Cloud se connect karne ke liye MVP Arduino library.

```cpp
#include <EmberSync.h>

EmberSync ember;

void setup() {
  Serial.begin(115200);
  ember.begin("EMBER-123456");  // Telegram /start se mila claim code
}

void loop() {
  ember.loop();
  ember.telemetry("temperature", 24.5);
  delay(5000);
}
```

## API

- `ember.begin(claimCode)` — WiFi + cloud setup
- `ember.loop()` — connection maintain
- `ember.telemetry(key, value)` — sensor/state value
- `ember.event(kind, detail)` — alert/event
- `ember.onCommand(handler)` — cloud command handler (production backend ke saath)
- `ember.onConfig(handler)` — remote config handler (production backend ke saath)
- `ember.isConnected()` — connection status

## Status

Ye v0.1.0 MVP hai. Default endpoint `https://api.embersync.in/device/event` hai.
Production version me MQTT/TLS, WiFi provisioning, OTA aur command/config
polling aayega.
