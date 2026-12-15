#include <Arduino.h>
#include <WiFi.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Update.h>
#include "UserProgram.h"

WebServer http(80);
DNSServer dns;
Preferences prefs;
String device, secret, ssid;
bool portal = false, online = false, writing = false, complete = false;
uint32_t retryAt, pressedAt, restartAt, lastChunk;

// One random per-board password for setup and a separate one for OTA.
String credential(const char* key) {
  String value = prefs.getString(key, "");
  if (value.length()) return value;
  char buf[33];
  snprintf(buf, sizeof(buf), "%08lx%08lx%08lx%08lx",
           (unsigned long)esp_random(), (unsigned long)esp_random(),
           (unsigned long)esp_random(), (unsigned long)esp_random());
  if (!prefs.putString(key, buf)) return "";
  return String(buf);
}

void setupPortal() {
  portal = true;
  WiFi.mode(WIFI_AP);
  // Bench testing only. Leave stored setup and OTA credentials untouched.
#ifdef KOTABIT_TEST_AP
  String password = "kotabit1";
#else
  String password = credential("setup");
#endif
  if (!password.length() || !WiFi.softAP(device.c_str(), password.c_str())) {
    Serial.println("AP failed");
    return;
  }
  Serial.printf("Setup AP: %s  Password: %s\n", device.c_str(), password.c_str());
  dns.start(53, "*", WiFi.softAPIP());
  http.on("/", HTTP_GET, [] {
    http.send(200, "text/html", R"html(
      <meta name=viewport content="width=device-width,initial-scale=1">
      <h2>Kotabit WiFi</h2><form method=post action=/wifi>
      <label>SSID 2.4 GHz <input name=s required maxlength=32></label><p>
      <label>Password <input type=password name=p maxlength=63></label><p>
      <button>Simpan dan restart</button></form>)html");
  });
  http.on("/wifi", HTTP_POST, [] {
    String s = http.arg("s"), p = http.arg("p");
    if (!s.length() || s.length() > 32 || p.length() > 63 ||
        (p.length() && p.length() < 8)) {
      http.send(400, "text/plain", "Periksa SSID dan password.");
      return;
    }
    if (!prefs.putString("pwd", "!" + p) || !prefs.putString("ssid", s)) {
      http.send(500, "text/plain", "Gagal menyimpan.");
      return;
    }
    http.send(200, "text/plain", "Tersimpan. Kembali ke WiFi rumah.");
    restartAt = millis() + 1000;
  });
  http.onNotFound([] {
    http.sendHeader("Location", "http://192.168.4.1/");
    http.send(302, "text/plain", "");
  });
  http.begin();
}

bool authorized() {
  return secret.length() && http.authenticate("kotabit", secret.c_str());
}

void cancelUpload() {
  if (writing) Update.abort();
  writing = complete = false;
}

void receiveFile() {
  HTTPUpload& file = http.upload();
  if (file.status == UPLOAD_FILE_START) {
    cancelUpload();
    if (!authorized() || file.name != "firmware") return;
    writing = Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH);
    lastChunk = millis();
  } else if (file.status == UPLOAD_FILE_WRITE && writing) {
    lastChunk = millis();
    if (Update.write(file.buf, file.currentSize) != file.currentSize) cancelUpload();
  } else if (file.status == UPLOAD_FILE_END && writing) {
    complete = file.totalSize > 0;
  } else if (file.status == UPLOAD_FILE_ABORTED) {
    cancelUpload();
  }
}

void finishUpload() {
  if (!authorized()) {
    cancelUpload();
    http.requestAuthentication();
    return;
  }
  if (!complete || !writing || !Update.end(true)) {
    cancelUpload();
    http.send(400, "text/plain", "Firmware gagal. Periksa file dan partisi.");
    return;
  }
  complete = writing = false;
  http.send(200, "text/plain", "OK. Restart...");
  restartAt = millis() + 1000;
}

void setupRoutes() {
  http.on("/api/status", HTTP_GET, [] {
    http.send(200, "application/json", String("{\"device\":\"") + device +
      "\",\"program\":\"" + UserProgram::name + "\",\"ip\":\"" +
      WiFi.localIP().toString() + "\"}");
  });
  http.on("/", HTTP_GET, [] {
    if (!authorized()) return http.requestAuthentication();
    http.send(200, "text/html", R"html(
      <h2>Kotabit OTA</h2><a href=/api/status>Status</a>
      <form method=post action=/api/ota enctype=multipart/form-data>
      <input type=file name=firmware accept=.bin required>
      <button>Upload firmware</button></form>)html");
  });
  http.on("/api/ota", HTTP_POST, finishUpload, receiveFile);
}

void setup() {
  Serial.begin(115200);
  pinMode(9, INPUT_PULLUP);
  delay(1200);
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  device = "kotabit-" + WiFi.macAddress();
  device.replace(":", "");
  device.toLowerCase();
  if (!prefs.begin("kotabit", false)) {
    Serial.println("NVS failed");
    return;
  }
  secret = credential("ota");
  Serial.printf("%s.local  OTA user: kotabit  Password: %s\n",
                device.c_str(), secret.c_str());
  ssid = prefs.getString("ssid", "");
  UserProgram::begin();
  if (!ssid.length()) {
    setupPortal();
    return;
  }
  setupRoutes();
  WiFi.setAutoReconnect(true);
  String pass = prefs.getString("pwd", "!").substring(1);
  WiFi.begin(ssid.c_str(), pass.c_str());
  retryAt = millis();
}

void loop() {
  uint32_t now = millis();
  if (restartAt) {
    if ((int32_t)(now - restartAt) >= 0) ESP.restart();
    delay(1);
    return;
  }
  if (digitalRead(9) == HIGH) pressedAt = 0;
  else if (!pressedAt) pressedAt = now;
  else if (now - pressedAt >= 5000) {
    cancelUpload();
    prefs.remove("ssid");
    prefs.remove("pwd");
    Serial.println("WiFi reset. Release BOOT.");
    while (digitalRead(9) == LOW) delay(10);
    ESP.restart();
  }
  static uint32_t lastStatus = 0;
  if (now - lastStatus >= 10000) {
    lastStatus = now;
    if (portal) {
      Serial.printf("[SETUP] SSID=%s IP=%s clients=%u uptime=%lus\n",
                    device.c_str(), WiFi.softAPIP().toString().c_str(),
                    (unsigned)WiFi.softAPgetStationNum(), (unsigned long)(now / 1000));
    } else {
      Serial.printf("[WiFi] %s IP=%s\n", WiFi.status() == WL_CONNECTED ? "connected" : "offline",
                    WiFi.localIP().toString().c_str());
    }
  }
  if (portal) {
    dns.processNextRequest();
    http.handleClient();
  } else if (ssid.length()) {
    bool connected = WiFi.status() == WL_CONNECTED;
    if (connected && !online) {
      Serial.println(WiFi.localIP());
      if (MDNS.begin(device.c_str())) MDNS.addService("http", "tcp", 80);
      http.begin();
    } else if (!connected && online) {
      cancelUpload();
      http.stop();
      MDNS.end();
      retryAt = now;
    }
    online = connected;
    if (writing && now - lastChunk > 30000) cancelUpload();
    if (online) http.handleClient();
    else if (now - retryAt >= 20000) {
      retryAt = now;
      WiFi.reconnect();
    }
  }
  if (!writing && !restartAt) UserProgram::tick(now, !portal);
  delay(1);
}
