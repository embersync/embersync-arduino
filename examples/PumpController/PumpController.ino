#if defined(ESP8266)
#include <ESP8266WiFi.h>
#else
#include <WiFi.h>
#endif
#include <EmberSync.h>

EmberSync ember;
const int TANK_SENSOR_PIN = 34;
const int PUMP_RELAY_PIN = 26;
bool pumpOn = false;

void setup() {
  Serial.begin(115200);
  pinMode(PUMP_RELAY_PIN, OUTPUT);
  WiFi.begin("YourSSID", "YourPassword");  // your Wi-Fi, your control
  ember.begin("EMBER-000000");  // claim code from Telegram /start
  ember.onCommand([](const String& command, const String& payload) {
    if (command == "pump_on") digitalWrite(PUMP_RELAY_PIN, HIGH);
    if (command == "pump_off") digitalWrite(PUMP_RELAY_PIN, LOW);
  });
}

void loop() {
  ember.loop();
  int tankLevel = map(analogRead(TANK_SENSOR_PIN), 0, 4095, 0, 100);
  ember.telemetry("tank_level", tankLevel);
  if (tankLevel <= 30 && !pumpOn) {
    pumpOn = true;
    digitalWrite(PUMP_RELAY_PIN, HIGH);
    ember.event("tank_low", "Tank level low, pump started");
  }
  if (tankLevel >= 95 && pumpOn) {
    pumpOn = false;
    digitalWrite(PUMP_RELAY_PIN, LOW);
    ember.event("tank_full", "Tank full, pump stopped");
  }
  delay(2000);
}
