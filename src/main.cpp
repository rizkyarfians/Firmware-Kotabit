#include <Arduino.h>
#include <WiFi.h>
#include <DNSServer.h>
#include <Studio.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Update.h>
#include "UserProgram.h"

WebServer http(80);
DNSServer dns;
Preferences prefs;
String device, secret;
bool writing = false, complete = false;
uint32_t restartAt, lastChunk;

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


void statusJson() {
  using namespace UserProgram;
  char body[360];
  snprintf(body, sizeof(body),
    R"({"device":"%s","ip":"192.168.4.1","program":"jemuran","adc":%d,"angle":%d,"target":%d,"wet":%u,"dry":%u,"inside":%u,"outside":%u,"speed":%u,"rules":%u})",
    device.c_str(), adc, angle, target, program.wet, program.dry, program.inside,
    program.outside, program.speed, program.rules);
  http.sendHeader("Cache-Control", "no-store");
  http.send(200, "application/json", body);
}

bool numberArg(const char* key, uint16_t& out) {
  String value = http.arg(key);
  if (!value.length() || value.length() > 4) return false;
  for (size_t i = 0; i < value.length(); i++)
    if (value[i] < '0' || value[i] > '9') return false;
  out = value.toInt();
  return true;
}

void saveProgram() {
  using namespace UserProgram;
  Program next{};
  if (http.header("X-Kotabit") != "studio" ||
      !numberArg("wet", next.wet) || !numberArg("dry", next.dry) ||
      !numberArg("inside", next.inside) || !numberArg("outside", next.outside) ||
      !numberArg("speed", next.speed) || !numberArg("rules", next.rules) || !next.valid()) {
    http.send(400, "text/plain", "Periksa blok dan batas sensor.");
    return;
  }
  if (prefs.putBytes("program1", &next, sizeof(next)) != sizeof(next)) {
    http.send(500, "text/plain", "Gagal menyimpan program.");
    return;
  }
  program = next;
  statusJson();
}

template<size_t N>
void asset(const char* mime, const unsigned char (&bytes)[N]) {
  http.sendHeader("Content-Encoding", "gzip");
  http.sendHeader("Cache-Control", "no-cache");
  http.send_P(200, mime, reinterpret_cast<const char*>(bytes), N);
}

void setupRoutes() {
  const char* keys[] = {"X-Kotabit"};
  http.collectHeaders(keys, 1);
  http.on("/", HTTP_GET, [] { asset("text/html; charset=utf-8", studio); });
  http.on("/blockly.js", HTTP_GET, [] { asset("application/javascript", blockly); });
  http.on("/license", HTTP_GET, [] { asset("text/plain", licenseText); });
  http.on("/api/status", HTTP_GET, statusJson);
  http.on("/api/program", HTTP_POST, saveProgram);
  http.on("/ota", HTTP_GET, [] {
    if (!authorized()) return http.requestAuthentication();
    http.send(200, "text/html", R"html(
      <meta name=viewport content="width=device-width,initial-scale=1">
      <h2>Kotabit OTA</h2><a href="/">Studio</a>
      <form method=post action=/api/ota enctype=multipart/form-data>
      <input type=file name=firmware accept=.bin required>
      <button>Upload firmware</button></form>)html");
  });
  http.on("/api/ota", HTTP_POST, finishUpload, receiveFile);
  http.onNotFound([] {
    if (http.uri().startsWith("/api/") || http.uri().startsWith("/media/")) {
      http.send(404, "text/plain", "");
      return;
    }
    http.sendHeader("Location", "http://192.168.4.1/");
    http.send(302, "text/plain", "");
  });
}

void setup() {
  Serial.begin(115200);
  delay(1200);
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  device = "kotabit-" + WiFi.macAddress();
  WiFi.mode(WIFI_AP);
  device.replace(":", "");
  device.toLowerCase();
  if (!prefs.begin("kotabit", false)) {
    Serial.println("NVS failed");
    return;
  }
  UserProgram::Program saved{};
  if (prefs.getBytesLength("program1") == sizeof(saved) &&
      prefs.getBytes("program1", &saved, sizeof(saved)) == sizeof(saved) && saved.valid())
    UserProgram::program = saved;
  UserProgram::begin();
  secret = credential("ota");
#ifdef KOTABIT_TEST_AP
  String password = "kotabit1";
#else
  String password = credential("setup");
#endif
  if (!password.length() || !WiFi.softAP(device.c_str(), password.c_str())) {
    Serial.println("AP failed");
    return;
  }
  Serial.printf("Studio AP: %s Password: %s\nOTA user: kotabit Password: %s\n",
                device.c_str(), password.c_str(), secret.c_str());
  dns.start(53, "*", WiFi.softAPIP());
  setupRoutes();
  http.begin();
}

void loop() {
  uint32_t now = millis();
  if (restartAt) {
    if ((int32_t)(now - restartAt) >= 0) ESP.restart();
    delay(1);
    return;
  }
  if (writing && now - lastChunk > 30000) cancelUpload();
  static uint32_t lastStatus;
  if (now - lastStatus >= 10000) {
    lastStatus = now;
    Serial.printf("[STUDIO] %s http://192.168.4.1 clients=%u ADC=%d angle=%d speed=%u\n",
                  device.c_str(), (unsigned)WiFi.softAPgetStationNum(), UserProgram::adc,
                  UserProgram::angle, UserProgram::program.speed);
  }
  dns.processNextRequest();
  http.handleClient();
  if (!writing && !restartAt) UserProgram::tick(millis());
  delay(1);
}
