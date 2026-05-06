#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_Si7021.h>


const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

WebServer server(80);
Adafruit_Si7021 sensor = Adafruit_Si7021();

const unsigned long MEASUREMENT_INTERVAL_MS = 1UL * 60UL * 1000UL;

struct Measurement {
  float temperatureC;
  float humidityPercent;
  unsigned long uptimeMs;
};

Measurement measurements[3];
int measurementCount = 0;
int nextMeasurementIndex = 0;

unsigned long lastMeasurementAt = 0;

// takes a measurement and stores it in the measurements array, 
// use a circular buffer approach to keep only the last 3 measurements
void takeMeasurement() {
  float temperatureC = sensor.readTemperature();
  float humidity = sensor.readHumidity();

  measurements[nextMeasurementIndex] = {
    temperatureC,
    humidity,
    millis()
  };

  nextMeasurementIndex = (nextMeasurementIndex + 1) % 3;

  if (measurementCount < 3) {
    measurementCount++;
  }

  // print the measurement to the serial console
  Serial.print("Temperature C: ");
  Serial.print(temperatureC);
  Serial.print(" | Humidity %: ");
  Serial.println(humidity);
}

void handleRoot() {
  server.send(200, "text/plain", "ESP32 server is running. Try /metrics");
}

void handleMetrics() {
  float tempSum = 0;
  float humiditySum = 0;

  String json = "{";

  json += "\"count\":";
  json += measurementCount;
  json += ",";

  json += "\"measurements\":[";

  for (int i = 0; i < measurementCount; i++) {
    int index;

    if (measurementCount < 3) {
      index = i;
    } else {
      index = (nextMeasurementIndex + i) % 3;
    }

    Measurement m = measurements[index];

    tempSum += m.temperatureC;
    humiditySum += m.humidityPercent;

    json += "{";
    json += "\"temperature_c\":";
    json += String(m.temperatureC, 2);
    json += ",";
    json += "\"humidity_percent\":";
    json += String(m.humidityPercent, 2);
    json += ",";
    json += "\"uptime_seconds\":";
    json += String(m.uptimeMs / 1000);
    json += "}";

    if (i < measurementCount - 1) {
      json += ",";
    }
  }

  json += "],";

  json += "\"average\":{";

  // calculate and include average temperature and humidity in the response
  if (measurementCount > 0) {
    json += "\"temperature_c\":";
    json += String(tempSum / measurementCount, 1);
    json += ",";
    json += "\"humidity_percent\":";
    json += String(humiditySum / measurementCount, 0);
  } else {
    json += "\"temperature_c\":null,";
    json += "\"humidity_percent\":null";
  }

  json += "}";

  json += "}";

  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Wire.begin(); // default ESP32 SDA/SCL pins

  if (!sensor.begin()) {
    Serial.println("Si7021 sensor not found. Check wiring.");
    while (true) {
      delay(1000);
    }
  }

  WiFi.softAP(ssid, password);

  Serial.println();
  Serial.println("WiFi AP started");
  Serial.print("SSID: ");
  Serial.println(ssid);
  Serial.print("IP: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/metrics", handleMetrics);

  server.begin();

  takeMeasurement(); // first reading immediately on boot
  lastMeasurementAt = millis();

  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();

  unsigned long now = millis();

  if (now - lastMeasurementAt >= MEASUREMENT_INTERVAL_MS) {
    takeMeasurement();
    lastMeasurementAt = now;
  }
}