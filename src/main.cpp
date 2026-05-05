#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>


const char* ssid = "<server_name>";
const char* password = "<your_password>";

WebServer server(80);

void handleRoot() {
  server.send(200, "text/plain", "ESP32 server is running. Try /data");
}

void handleData() {
  String json = "{";
  json += "\"status\":\"ok\",";
  json += "\"value\":42";
  json += "}";

  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);

  WiFi.softAP(ssid, password);

  Serial.println();
  Serial.println("WiFi AP started");
  Serial.print("SSID: ");
  Serial.println(ssid);
  Serial.print("IP: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/data", handleData);

  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
}