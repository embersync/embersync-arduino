#include <EmberSync.h>

EmberSync ember;

void setup() {
  Serial.begin(115200);
  ember.begin("EMBER-000000");  // Telegram /start wala claim code daalo
}

void loop() {
  ember.loop();
  ember.telemetry("temperature", 24.5);
  delay(5000);
}
