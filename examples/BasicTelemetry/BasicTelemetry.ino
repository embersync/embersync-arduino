#include <WiFi.h>
#include <EmberSync.h>

EmberSync ember;

void setup() {
  Serial.begin(115200);
  WiFi.begin("YourSSID", "YourPassword");  // your Wi-Fi, your control
  ember.begin("EMBER-000000");  // claim code from Telegram /start
}

void loop() {
  ember.loop();
  ember.telemetry("temperature", 24.5);
  delay(5000);
}
