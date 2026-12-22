// Board-independent example: you control Wi-Fi/internet, EmberSync does alerts.
#include <EmberSync.h>

EmberSync ember;

void setup() {
  Serial.begin(115200);
  // 1. Connect to internet your way (any board, any network stack).
  // 2. Tell EmberSync how to POST JSON over HTTPS:
  ember.setTransport([](const String& url, const String& body) {
    Serial.println(url);
    Serial.println(body);
    // TODO: HTTPS POST body to url, return true on HTTP 2xx
    return true;
  });
  ember.begin("EMBER-000000");  // claim code from Telegram /start
  ember.event("online", "Device online");
}

void loop() {
  ember.loop();
  delay(1000);
}
