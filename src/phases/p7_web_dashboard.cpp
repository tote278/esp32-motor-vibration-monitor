#include <Arduino.h>
#include <DNSServer.h>
#include <WiFi.h>

#include <math.h>

#include "config.h"
#include "telemetry_types.h"
#include "web_server_manager.h"

namespace {
DNSServer dnsServer;
ClassifierConfig classifierConfig;
WebServerManager webServerManager;
uint32_t sequence = 0;
uint32_t lastBroadcastMs = 0;
uint32_t lastStatusMs = 0;
bool passReported = false;

bool validateConfig(const ClassifierConfig& proposed, String& errorMessage) {
  if (proposed.rpmStrongEnter <= 0.0f ||
      proposed.rpmDangerEnter <= proposed.rpmStrongEnter ||
      proposed.rpmStrongExit >= proposed.rpmStrongEnter ||
      proposed.rpmDangerExit >= proposed.rpmDangerEnter ||
      proposed.rmsStrongEnter <= 0.0f ||
      proposed.rmsDangerEnter <= proposed.rmsStrongEnter ||
      proposed.rmsStrongExit >= proposed.rmsStrongEnter ||
      proposed.rmsDangerExit >= proposed.rmsDangerEnter ||
      proposed.stoppedRpm < 0.0f ||
      proposed.stoppedRpm >= proposed.rpmStrongEnter ||
      proposed.strongConfirmWindows < 1 ||
      proposed.strongConfirmWindows > 20 ||
      proposed.dangerConfirmWindows < 1 ||
      proposed.dangerConfirmWindows > 20 ||
      proposed.recoveryConfirmWindows < 1 ||
      proposed.recoveryConfirmWindows > 30) {
    errorMessage = "Cau hinh nguong khong hop le";
    return false;
  }
  return true;
}

void startSoftAccessPoint() {
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  const IPAddress localIp(AP_IP_1, AP_IP_2, AP_IP_3, AP_IP_4);
  const IPAddress subnet(255, 255, 255, 0);
  WiFi.softAPConfig(localIp, localIp, subnet);
  const bool started =
      WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, false, AP_MAX_CLIENTS);
  if (!started) {
    Serial.println("SMOKE,P7,FAIL,reason=SOFTAP_START_FAILED");
    return;
  }
  dnsServer.start(53, "*", WiFi.softAPIP());
  Serial.printf("SOFTAP: [PASS] SSID=%s IP=%s\n",
                AP_SSID,
                WiFi.softAPIP().toString().c_str());
}

void broadcastSyntheticTelemetry() {
  const float phase = static_cast<float>(sequence % 60) / 60.0f;
  Measurement measurement;
  measurement.espMs = millis();
  measurement.rpm = 250.0f + 100.0f * sinf(phase * 2.0f * PI);
  measurement.direction = 1;
  measurement.rmsX = 1.0f + 0.2f * sinf(phase * 2.0f * PI);
  measurement.rmsY = 1.3f;
  measurement.rmsZ = 0.9f;
  measurement.rmsTotal = sqrtf(
      measurement.rmsX * measurement.rmsX +
      measurement.rmsY * measurement.rmsY +
      measurement.rmsZ * measurement.rmsZ);
  measurement.p2pX = 3.0f;
  measurement.p2pY = 3.5f;
  measurement.p2pZ = 2.7f;
  measurement.mpuTemperatureC = 31.0f;
  measurement.sampleCount = 200;
  measurement.effectiveSampleRate = 200.0f;
  measurement.windowDurationMs = 1000;

  ClassificationResult classification;
  classification.state = measurement.rpm >= 325.0f
                             ? MotorState::STRONG
                             : MotorState::SAFE;
  classification.rawState = classification.state;
  classification.healthScore =
      classification.state == MotorState::STRONG ? 60 : 88;
  classification.reasonCode =
      classification.state == MotorState::STRONG
          ? "P7_SYNTHETIC_STRONG"
          : "P7_SYNTHETIC_SAFE";
  classification.message = "Du lieu tong hop kiem tra dashboard";
  classification.recommendation = "Xac minh WebSocket cap nhat moi giay";

  webServerManager.broadcastTelemetry(
      ++sequence, measurement, classification, true, 0x68);
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(700);
  Serial.println();
  Serial.println("===== P7: WEB + DASHBOARD VERIFICATION =====");
  startSoftAccessPoint();
  webServerManager.begin(&classifierConfig, validateConfig);
  Serial.println("Open http://192.168.4.1 and verify WebSocket ONLINE");
}

void loop() {
  dnsServer.processNextRequest();
  webServerManager.loop();
  webServerManager.updateMqttStatus(
      false, -4, 0, 0, 0, 0, MQTT_BROKER_HOST);

  const uint32_t now = millis();
  if (now - lastBroadcastMs >= 1000) {
    lastBroadcastMs = now;
    broadcastSyntheticTelemetry();
  }

  if (now - lastStatusMs >= 5000) {
    lastStatusMs = now;
    Serial.printf("P7_STATUS,http_packets=%lu,ws_clients=%u,bytes=%llu,"
                  "reconnects=%lu\n",
                  static_cast<unsigned long>(webServerManager.packetsSent()),
                  webServerManager.webSocketClients(),
                  static_cast<unsigned long long>(webServerManager.bytesSent()),
                  static_cast<unsigned long>(webServerManager.reconnectCount()));
  }

  if (!passReported && webServerManager.webSocketClients() > 0 &&
      webServerManager.packetsSent() >= 5) {
    passReported = true;
    Serial.println("===== P7 SUMMARY =====");
    Serial.println("HTTP dashboard:     [PASS]");
    Serial.println("WebSocket client:   [PASS]");
    Serial.println("Realtime telemetry: [PASS]");
    Serial.println("Overall P7:         [PASS]");
    Serial.printf("SMOKE,P7,PASS,ws_clients=%u,packets=%lu\n",
                  webServerManager.webSocketClients(),
                  static_cast<unsigned long>(webServerManager.packetsSent()));
  }

  delay(0);
}
