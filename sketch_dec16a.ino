#include <WiFi.h>
#include <WebServer.h>
#include <PubSubClient.h>
#include "DHT.h"

// ================= KONFIGURASI DHT11 =================
#define DHTPIN 4
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// ================= KONFIGURASI WIFI ==================
const char* ssid = "Infinix HOT 60 Pro+";
const char* password = "28282828";

// ================= KONFIGURASI MQTT ==================
// Default: Broker publik gratis (praktis untuk hotspot HP & tidak terhalang Firewall)
// Jika memakai Mosquitto lokal di laptop, ganti dengan IP WiFi laptop (misal: "192.168.43.100")
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;
const char* mqtt_topic = "iot/kuliah/mrazzan/esp32/dht11";

WiFiClient espClient;
PubSubClient mqttClient(espClient);

// ================= WEB SERVER LOKAL ==================
WebServer server(80);

// ================= VARIABEL SENSOR & TIMER ===========
float temperature = 0;
float humidity = 0;
bool sensorValid = false;

unsigned long lastRead = 0;
const unsigned long readInterval = 2000; // Baca & kirim tiap 2 detik

unsigned long lastMqttReconnectAttempt = 0;
const unsigned long mqttReconnectInterval = 5000; // Coba reconnect MQTT tiap 5 detik

// Membuat JSON payload dari data sensor terbaru
String buildJsonPayload() {
  char buffer[210];
  snprintf(
    buffer,
    sizeof(buffer),
    "{\"temperature\":%.1f,\"humidity\":%.1f,\"valid\":%s,\"mqtt\":%s,\"ip\":\"%s\"}",
    sensorValid ? temperature : 0.0,
    sensorValid ? humidity : 0.0,
    sensorValid ? "true" : "false",
    mqttClient.connected() ? "true" : "false",
    WiFi.localIP().toString().c_str()
  );
  return String(buffer);
}

// Halaman utama WebServer Modern (Auto-refresh mulus dengan Fetch API tanpa kedip)
void handleRoot() {
  String html = R"rawliteral(<!DOCTYPE html>
<html lang="id">
<head>
  <meta charset="UTF-8"/>
  <meta name="viewport" content="width=device-width,initial-scale=1"/>
  <title>ESP32 Smart Environment Monitor</title>
  <style>
    *{box-sizing:border-box;margin:0;padding:0}
    body{font-family:'Segoe UI',system-ui,sans-serif;background:#0f172a;color:#f8fafc;min-height:100vh;padding:24px 16px;display:flex;justify-content:center;align-items:center}
    .wrap{width:100%;max-width:680px}
    .hero{background:linear-gradient(135deg,#1e3a8a,#0284c7);border-radius:20px;padding:24px;box-shadow:0 16px 36px rgba(2,132,199,.28);margin-bottom:18px}
    .badges{display:flex;flex-wrap:wrap;gap:8px;margin-bottom:10px}
    .pill{font-size:12px;font-weight:700;padding:4px 11px;border-radius:99px;background:rgba(255,255,255,.15)}
    .ok{background:rgba(16,185,129,.25);color:#6ee7b7;border:1px solid rgba(52,211,153,.4)}
    .err{background:rgba(239,68,68,.28);color:#fca5a5;border:1px solid rgba(248,113,113,.4)}
    h1{font-size:22px;font-weight:800;margin-bottom:4px}
    .sub{font-size:13px;color:#bae6fd}
    .grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(240px,1fr));gap:16px}
    .card{background:#1e293b;border:1px solid #334155;border-radius:18px;padding:22px;position:relative;overflow:hidden}
    .card::before{content:'';position:absolute;top:0;left:0;right:0;height:4px}
    .c-t::before{background:linear-gradient(90deg,#f97316,#ef4444)}
    .c-h::before{background:linear-gradient(90deg,#38bdf8,#0284c7)}
    .lbl{font-size:13px;color:#94a3b8;font-weight:600;margin-bottom:8px}
    .val{font-size:42px;font-weight:800;line-height:1;margin-bottom:14px}
    .unit{font-size:18px;color:#94a3b8;font-weight:600}
    .bar{height:8px;background:#0f172a;border-radius:99px;overflow:hidden}
    .fill{height:100%;border-radius:99px;transition:width .5s ease}
    .f-t{background:linear-gradient(90deg,#38bdf8,#10b981,#f59e0b,#ef4444)}
    .f-h{background:linear-gradient(90deg,#38bdf8,#0284c7)}
    .foot{margin-top:16px;text-align:center;font-size:12px;color:#64748b}
    .foot a{color:#38bdf8;text-decoration:none}
  </style>
</head>
<body>
  <div class="wrap">
    <div class="hero">
      <div class="badges">
        <span id="stSensor" class="pill">Memuat sensor...</span>
        <span id="stMqtt" class="pill">MQTT...</span>
        <span class="pill">GPIO 4 • DHT11</span>
      </div>
      <h1>ESP32 Smart Environment Monitor</h1>
      <p class="sub">IP Perangkat: <b id="ipAddr">-</b> • Update Otomatis tiap 2 Detik</p>
    </div>
    <div class="grid">
      <div class="card c-t">
        <div class="lbl">🌡️ Suhu Udara</div>
        <div class="val"><span id="tVal">--</span> <span class="unit">&deg;C</span></div>
        <div class="bar"><div id="tBar" class="fill f-t" style="width:0%"></div></div>
      </div>
      <div class="card c-h">
        <div class="lbl">💧 Kelembapan Udara</div>
        <div class="val"><span id="hVal">--</span> <span class="unit">%</span></div>
        <div class="bar"><div id="hBar" class="fill f-h" style="width:0%"></div></div>
      </div>
    </div>
    <p class="foot">Endpoint API JSON: <a href="/data">/data</a> • Terintegrasi dengan Node-RED MQTT</p>
  </div>
  <script>
    async function refreshData(){
      try{
        const r = await fetch('/data');
        const d = await r.json();
        document.getElementById('ipAddr').textContent = d.ip || location.host;
        const stS = document.getElementById('stSensor');
        const stM = document.getElementById('stMqtt');
        if(d.valid){
          document.getElementById('tVal').textContent = Number(d.temperature).toFixed(1);
          document.getElementById('hVal').textContent = Number(d.humidity).toFixed(1);
          document.getElementById('tBar').style.width = Math.min(100,Math.max(0,(d.temperature/50)*100))+'%';
          document.getElementById('hBar').style.width = Math.min(100,Math.max(0,d.humidity))+'%';
          stS.textContent = '● Sensor DHT11 Aktif';
          stS.className = 'pill ok';
        } else {
          stS.textContent = '● Gagal Baca DHT11';
          stS.className = 'pill err';
        }
        stM.textContent = d.mqtt ? '● MQTT Terhubung' : '● MQTT Terputus';
        stM.className = 'pill ' + (d.mqtt ? 'ok' : 'err');
      }catch(e){}
    }
    refreshData();
    setInterval(refreshData, 2000);
  </script>
</body>
</html>)rawliteral";

  server.send(200, "text/html", html);
}

// Endpoint JSON untuk integrasi HTTP alternatif (/data)
void handleData() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", buildJsonPayload());
}

// Koneksi ulang ke MQTT Broker secara non-blocking
bool reconnectMQTT() {
  // Gunakan MAC Address unik ESP32 agar Client ID tidak bentrok di broker publik
  String clientId = "ESP32-DHT11-" + String((uint32_t)ESP.getEfuseMac(), HEX);

  Serial.print("Menghubungkan ke MQTT Broker (");
  Serial.print(mqtt_server);
  Serial.print(") sebagai ");
  Serial.print(clientId);
  Serial.print(" ... ");

  if (mqttClient.connect(clientId.c_str())) {
    Serial.println("Terhubung!");
    return true;
  } else {
    Serial.print("Gagal, kode rc=");
    Serial.print(mqttClient.state());
    Serial.println(" (coba lagi dalam 5 detik)");
    return false;
  }
}

// Membaca sensor DHT11 dan publish ke MQTT
void readAndPublishSensor() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    sensorValid = false;
    Serial.println("Gagal membaca sensor DHT11! Periksa kabel/pin GPIO 4.");
    return;
  }

  humidity = h;
  temperature = t;
  sensorValid = true;

  Serial.print("Suhu: ");
  Serial.print(temperature, 1);
  Serial.print(" C | Kelembapan: ");
  Serial.print(humidity, 1);
  Serial.println(" %");

  // Kirim data JSON ke Node-RED melalui MQTT jika terhubung
  if (mqttClient.connected()) {
    String payload = buildJsonPayload();
    bool published = mqttClient.publish(mqtt_topic, payload.c_str());

    if (published) {
      Serial.print("Publish MQTT [");
      Serial.print(mqtt_topic);
      Serial.print("]: ");
      Serial.println(payload);
    } else {
      Serial.println("Gagal mem-publish pesan MQTT!");
    }
  } else {
    Serial.println("MQTT belum terhubung, melewati publish...");
  }
}

void setup() {
  Serial.begin(115200);

  dht.begin();

  Serial.println();
  Serial.println("Memulai ESP32 DHT11 + MQTT Node-RED...");

  // Mode Station + Auto Reconnect WiFi
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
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

  // Konfigurasi MQTT Broker
  mqttClient.setServer(mqtt_server, mqtt_port);
  reconnectMQTT();
  lastMqttReconnectAttempt = millis();

  // Konfigurasi WebServer lokal
  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.begin();

  Serial.println("Web Server berjalan! Buka http://" + WiFi.localIP().toString());

  // Agar pembacaan pertama langsung dilakukan saat masuk loop()
  lastRead = millis() - readInterval;
}

void loop() {
  // Menangani request dari browser ke WebServer lokal
  server.handleClient();

  // Menjaga koneksi MQTT tetap hidup (non-blocking)
  if (WiFi.status() == WL_CONNECTED) {
    if (!mqttClient.connected()) {
      unsigned long now = millis();
      if (now - lastMqttReconnectAttempt >= mqttReconnectInterval) {
        lastMqttReconnectAttempt = now;
        reconnectMQTT();
      }
    } else {
      mqttClient.loop();
    }
  }

  // Membaca sensor & kirim ke MQTT setiap 2 detik
  if (millis() - lastRead >= readInterval) {
    lastRead = millis();
    readAndPublishSensor();
  }
}
