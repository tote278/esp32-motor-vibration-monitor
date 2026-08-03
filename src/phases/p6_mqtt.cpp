#include <Arduino.h>
#include <WiFi.h>

#include <math.h>

#include "config.h"
#include "mqtt_manager.h"
#include "telemetry_types.h"

namespace {
MqttManager mqttManager;
uint32_t sequence = 0;
uint32_t lastPublishMs = 0;
uint32_t lastStatusMs = 0;
bool passReported = false;

void startSoftAccessPoint() {
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  const IPAddress localIp(AP_IP_1, AP_IP_2, AP_IP_3, AP_IP_4);
  const IPAddress subnet(255, 255, 255, 0);
  WiFi.softAPConfig(localIp, localIp, subnet);
  const bool started =
      WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, false, AP_MAX_CLIENTS);
  Serial.printf("SOFTAP: [%s] SSID=%s IP=%s\n",
                started ? "PASS" : "FAIL",
                AP_SSID,
                WiFi.softAPIP().toString().c_str());
}

void enqueueSyntheticTelemetry() {
  const float phase = static_cast<float>(sequence % 60) / 60.0f;
  Measurement measurement;
  measurement.espMs = millis();
  measurement.rpm = 200.0f + 50.0f * sinf(phase * 2.0f * PI);
  measurement.direction = 1;
  measurement.rmsX = 0.8f;
  measurement.rmsY = 1.0f;
  measurement.rmsZ = 0.6f;
  measurement.rmsTotal = sqrtf(
      measurement.rmsX * measurement.rmsX +
      measurement.rmsY * measurement.rmsY +
      measurement.rmsZ * measurement.rmsZ);
  measurement.p2pX = 2.4f;
  measurement.p2pY = 2.8f;
  measurement.p2pZ = 2.0f;
  measurement.mpuTemperatureC = 31.5f;
  measurement.sampleCount = 200;
  measurement.effectiveSampleRate = 200.0f;
  measurement.windowDurationMs = 1000;

  ClassificationResult classification;
  classification.state = MotorState::SAFE;
  classification.rawState = MotorState::SAFE;
  classification.healthScore = 88;
  classification.reasonCode = "P6_SYNTHETIC_SMOKE";
  classification.message = "Telemetry tong hop kiem tra MQTT";
  classification.recommendation = "Xac minh broker nhan du lieu 1 Hz";

  const uint32_t currentSequence = ++sequence;
  mqttManager.enqueueTelemetry(
      currentSequence, measurement, classification, true, 0x68);
  Serial.printf("P6_ENQUEUE,seq=%lu,rpm=%.2f,rms=%.3f\n",
                static_cast<unsigned long>(currentSequence),
                measurement.rpm,
                measurement.rmsTotal);
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(700);
  Serial.println();
  Serial.println("===== P6: MQTT MANAGER VERIFICATION =====");
  startSoftAccessPoint();
  mqttManager.begin();
  Serial.println("Connect laptop to ESP32 SoftAP and run Mosquitto at 192.168.4.2:1883");
}

void loop() {
  const uint32_t now = millis();
  if (now - lastPublishMs >= 1000) {
    lastPublishMs = now;
    enqueueSyntheticTelemetry();
  }

  if (now - lastStatusMs >= 5000) {
    lastStatusMs = now;
    Serial.printf("P6_STATUS,connected=%u,state=%d,reconnects=%lu,"
                  "published=%lu,bytes=%lu,dropped=%lu\n",
                  mqttManager.connected(),
                  mqttManager.state(),
                  static_cast<unsigned long>(mqttManager.reconnectCount()),
                  static_cast<unsigned long>(mqttManager.publishedPackets()),
                  static_cast<unsigned long>(mqttManager.publishedBytes()),
                  static_cast<unsigned long>(mqttManager.droppedFrames()));
  }

  if (!passReported && mqttManager.connected() &&
      mqttManager.publishedPackets() >= 5 &&
      mqttManager.droppedFrames() == 0) {
    passReported = true;
    Serial.println("===== P6 SUMMARY =====");
    Serial.println("Broker connection: [PASS]");
    Serial.println("Telemetry 1 Hz:     [PASS]");
    Serial.println("Dropped frames:     [PASS] - 0");
    Serial.println("Overall P6:         [PASS]");
    Serial.printf("SMOKE,P6,PASS,published=%lu,reconnects=%lu,dropped=0\n",
                  static_cast<unsigned long>(mqttManager.publishedPackets()),
                  static_cast<unsigned long>(mqttManager.reconnectCount()));
  }

  delay(1);
}
