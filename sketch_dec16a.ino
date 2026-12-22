#include <WiFi.h>
#include <WebServer.h>
#include "DHT.h"

// Konfigurasi DHT11
#define DHTPIN 4
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// Konfigurasi WiFi
const char* ssid = "Redmi Note 10 Pro";
const char* password = "mrazzan9";

// Web Server
WebServer server(80);

// Variabel sensor
float temperature = 0;
float humidity = 0;
bool sensorValid = false;

// Interval pembacaan sensor
unsigned long lastRead = 0;
const unsigned long readInterval = 2000;

// Halaman utama WebServer
void handleRoot() {

  String html = "<!DOCTYPE html><html>";
  html += "<head>";
  html += "<meta http-equiv='refresh' content='3'/>";
  html += "<title>Monitoring Suhu & Kelembapan</title>";
  html += "</head>";

  html += "<body style='font-family:Arial;text-align:center;'>";
  html += "<h1>ESP32 Monitoring Suhu & Kelembapan</h1>";

  if (!sensorValid) {
    html += "<h2>Gagal membaca sensor DHT11</h2>";
  } else {
    html += "<p><b>Suhu:</b> ";
    html += String(temperature, 1);
    html += " &deg;C</p>";

    html += "<p><b>Kelembapan:</b> ";
    html += String(humidity, 1);
    html += " %</p>";
  }

  html += "</body></html>";

  server.send(200, "text/html", html);
}

// Membaca sensor DHT11
void readSensor() {

  humidity = dht.readHumidity();
  temperature = dht.readTemperature();

  if (isnan(humidity) || isnan(temperature)) {
    sensorValid = false;

    Serial.println("Gagal membaca sensor DHT11!");
    return;
  }

  sensorValid = true;

  Serial.print("Suhu: ");
  Serial.print(temperature);
  Serial.print(" C | Kelembapan: ");
  Serial.print(humidity);
  Serial.println(" %");
}

void setup() {

  Serial.begin(115200);

  dht.begin();

  Serial.println();
  Serial.println("Memulai ESP32...");

  // Koneksi WiFi
  WiFi.begin(ssid, password);

  Serial.print("Menghubungkan ke WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi Terhubung!");

  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // Konfigurasi WebServer
  server.on("/", handleRoot);
  server.begin();

  Serial.println("Web Server berjalan!");

  // Agar pembacaan pertama langsung dilakukan
  lastRead = millis() - readInterval;
}

void loop() {

  // Menangani request dari browser
  server.handleClient();

  // Membaca sensor setiap 2 detik
  if (millis() - lastRead >= readInterval) {

    lastRead = millis();

    readSensor();
  }
}
