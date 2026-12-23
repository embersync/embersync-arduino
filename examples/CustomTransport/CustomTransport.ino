// Custom transport over Wi-Fi: you control Wi-Fi, EmberSync does alerts.
// Works on ESP32 and ESP8266. For other boards, replace the transport
// function body with your own HTTPS POST (Ethernet, GSM, etc.).
#include <EmberSync.h>
#if defined(ESP8266)
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#else
#include <WiFi.h>
#include <HTTPClient.h>
#endif
#include <WiFiClientSecure.h>

EmberSync ember;

const char* SSID = "YourSSID";
const char* PASSWORD = "YourPassword";

void setup() {
  Serial.begin(115200);

  // 1. Connect to Wi-Fi your way. EmberSync never touches Wi-Fi.
  WiFi.begin(SSID, PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi connected");

  // 2. Tell EmberSync how to POST JSON over HTTPS.
  ember.setTransport([](const String& url, const String& body) {
    WiFiClientSecure client;
    client.setInsecure();  // demo only; use a root CA certificate in production
    HTTPClient http;
    if (!http.begin(client, url)) return false;
    http.addHeader("Content-Type", "application/json");
    int code = http.POST(body);
    http.end();
    Serial.printf("POST %s -> %d\n", url.c_str(), code);
    return code >= 200 && code < 300;
  });

  // 3. Claim code from the EmberSync Telegram bot (/claim).
  ember.begin("EMBER-000000");
  ember.event("online", "Device online");
}

void loop() {
  ember.loop();
  delay(1000);
}
