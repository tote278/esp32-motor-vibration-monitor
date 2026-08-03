// P8: full end-to-end firmware.
#include <Arduino.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <WiFi.h>

#include "config.h"
#include "encoder_manager.h"
#include "mqtt_manager.h"
#include "sensor_manager.h"
#include "telemetry_types.h"
#include "vibration_classifier.h"
#include "web_server_manager.h"

DNSServer dnsServer;
Preferences preferences;
ClassifierConfig classifierConfig;
VibrationClassifier classifier(classifierConfig);
SensorManager sensorManager;
WebServerManager webServerManager;
MqttManager mqttManager;

bool sensorOnline = false;
uint32_t lastSensorRetryMs = 0;
uint32_t telemetrySequence = 0;

namespace {
void loadConfigFromNvs() {
  preferences.begin("motorcfg", true);
  classifierConfig.rpmStrongEnter = preferences.getFloat("rsEn", DEFAULT_RPM_STRONG_ENTER);
  classifierConfig.rpmStrongExit = preferences.getFloat("rsEx", DEFAULT_RPM_STRONG_EXIT);
  classifierConfig.rpmDangerEnter = preferences.getFloat("rdEn", DEFAULT_RPM_DANGER_ENTER);
  classifierConfig.rpmDangerExit = preferences.getFloat("rdEx", DEFAULT_RPM_DANGER_EXIT);
  classifierConfig.rmsStrongEnter = preferences.getFloat("vsEn", DEFAULT_RMS_STRONG_ENTER);
  classifierConfig.rmsStrongExit = preferences.getFloat("vsEx", DEFAULT_RMS_STRONG_EXIT);
  classifierConfig.rmsDangerEnter = preferences.getFloat("vdEn", DEFAULT_RMS_DANGER_ENTER);
  classifierConfig.rmsDangerExit = preferences.getFloat("vdEx", DEFAULT_RMS_DANGER_EXIT);
  classifierConfig.stoppedRpm = preferences.getFloat("stopRpm", DEFAULT_STOPPED_RPM);
  classifierConfig.strongConfirmWindows = preferences.getUChar("sConfirm", DEFAULT_STRONG_CONFIRM_WINDOWS);
  classifierConfig.dangerConfirmWindows = preferences.getUChar("dConfirm", DEFAULT_DANGER_CONFIRM_WINDOWS);
  classifierConfig.recoveryConfirmWindows = preferences.getUChar("rConfirm", DEFAULT_RECOVERY_CONFIRM_WINDOWS);
  preferences.end();
}

void saveConfigToNvs(const ClassifierConfig& config) {
  preferences.begin("motorcfg", false);
  preferences.putFloat("rsEn", config.rpmStrongEnter);
  preferences.putFloat("rsEx", config.rpmStrongExit);
  preferences.putFloat("rdEn", config.rpmDangerEnter);
  preferences.putFloat("rdEx", config.rpmDangerExit);
  preferences.putFloat("vsEn", config.rmsStrongEnter);
  preferences.putFloat("vsEx", config.rmsStrongExit);
  preferences.putFloat("vdEn", config.rmsDangerEnter);
  preferences.putFloat("vdEx", config.rmsDangerExit);
  preferences.putFloat("stopRpm", config.stoppedRpm);
  preferences.putUChar("sConfirm", config.strongConfirmWindows);
  preferences.putUChar("dConfirm", config.dangerConfirmWindows);
  preferences.putUChar("rConfirm", config.recoveryConfirmWindows);
  preferences.end();
}

bool validateAndApplyConfig(const ClassifierConfig& proposed, String& errorMessage) {
  if (proposed.rpmStrongEnter <= 0.0f || proposed.rpmDangerEnter <= 0.0f ||
      proposed.rmsStrongEnter <= 0.0f || proposed.rmsDangerEnter <= 0.0f) {
    errorMessage = "Ngưỡng vào phải lớn hơn 0";
    return false;
  }
  if (proposed.rpmStrongExit >= proposed.rpmStrongEnter ||
      proposed.rpmDangerExit >= proposed.rpmDangerEnter ||
      proposed.rmsStrongExit >= proposed.rmsStrongEnter ||
      proposed.rmsDangerExit >= proposed.rmsDangerEnter) {
    errorMessage = "Ngưỡng thoát phải nhỏ hơn ngưỡng vào tương ứng";
    return false;
  }
  if (proposed.rpmStrongEnter >= proposed.rpmDangerEnter ||
      proposed.rmsStrongEnter >= proposed.rmsDangerEnter) {
    errorMessage = "Ngưỡng rung mạnh phải nhỏ hơn ngưỡng nguy hiểm";
    return false;
  }
  if (proposed.stoppedRpm < 0.0f || proposed.stoppedRpm >= proposed.rpmStrongEnter) {
    errorMessage = "Ngưỡng motor dừng không hợp lệ";
    return false;
  }
  if (proposed.strongConfirmWindows < 1 || proposed.strongConfirmWindows > 20 ||
      proposed.dangerConfirmWindows < 1 || proposed.dangerConfirmWindows > 20 ||
      proposed.recoveryConfirmWindows < 1 || proposed.recoveryConfirmWindows > 30) {
    errorMessage = "Số cửa sổ xác nhận nằm ngoài giới hạn";
    return false;
  }

  classifierConfig = proposed;
  classifier.setConfig(classifierConfig);
  saveConfigToNvs(classifierConfig);
  Serial.println("INFO,CONFIG_UPDATED");
  return true;
}

void startSoftAccessPoint() {
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);

  const IPAddress localIp(AP_IP_1, AP_IP_2, AP_IP_3, AP_IP_4);
  const IPAddress gateway(AP_IP_1, AP_IP_2, AP_IP_3, AP_IP_4);
  const IPAddress subnet(255, 255, 255, 0);
  WiFi.softAPConfig(localIp, gateway, subnet);

  const bool started = WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, false, AP_MAX_CLIENTS);
  if (!started) {
    Serial.println("ERROR,SOFT_AP_START_FAILED");
    return;
  }

  dnsServer.start(53, "*", WiFi.softAPIP());

  Serial.println("INFO,SOFT_AP_STARTED");
  Serial.printf("INFO,SSID=%s\n", AP_SSID);
  Serial.printf("INFO,IP=%s\n", WiFi.softAPIP().toString().c_str());
}

void printSerialTelemetry(const Measurement& m, const ClassificationResult& result) {
  // Giữ định dạng CSV cũ để vẫn có thể kiểm tra bằng Serial Monitor/Python.
  Serial.print("DATA,");
  Serial.print(m.espMs);
  Serial.print(',');
  Serial.print(m.rpm, 2);
  Serial.print(',');
  Serial.print(m.direction);
  Serial.print(',');
  Serial.print(m.rmsX, 6);
  Serial.print(',');
  Serial.print(m.rmsY, 6);
  Serial.print(',');
  Serial.print(m.rmsZ, 6);
  Serial.print(',');
  Serial.print(m.rmsTotal, 6);
  Serial.print(',');
  Serial.print(m.p2pX, 6);
  Serial.print(',');
  Serial.print(m.p2pY, 6);
  Serial.print(',');
  Serial.print(m.p2pZ, 6);
  Serial.print(',');
  Serial.print(m.sampleCount);
  Serial.print(',');
  Serial.print(m.effectiveSampleRate, 2);
  Serial.print(',');
  Serial.println(motorStateToString(result.state));
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(700);

  Serial.println();
  Serial.println("INFO,ESP32_MOTOR_VIBRATION_WEB_V3_MQTT");
  Serial.printf("INFO,FIRMWARE=%s\n", FIRMWARE_VERSION);

  loadConfigFromNvs();
  classifier.setConfig(classifierConfig);

  EncoderManager::begin();
  sensorOnline = sensorManager.begin();
  if (sensorOnline) {
    Serial.printf("INFO,MPU6050_FOUND=0x%02X\n", sensorManager.address());
  } else {
    Serial.println("ERROR,MPU6050_NOT_FOUND");
  }

  startSoftAccessPoint();
  mqttManager.begin();
  webServerManager.begin(&classifierConfig, validateAndApplyConfig);

  Serial.println("INFO,OPEN_BROWSER=http://192.168.4.1");
  Serial.println("INFO,FORMAT=DATA,esp_ms,rpm,direction,rms_x,rms_y,rms_z,rms_total,p2p_x,p2p_y,p2p_z,sample_count,effective_fs,state");
}

void loop() {
  dnsServer.processNextRequest();
  webServerManager.loop();
  webServerManager.updateMqttStatus(
      mqttManager.connected(),
      mqttManager.state(),
      mqttManager.reconnectCount(),
      mqttManager.publishedPackets(),
      mqttManager.publishedBytes(),
      mqttManager.droppedFrames(),
      mqttManager.brokerAddress());

  if (!sensorOnline) {
    if (millis() - lastSensorRetryMs >= 5000) {
      lastSensorRetryMs = millis();
      sensorOnline = sensorManager.begin();
      if (sensorOnline) {
        Serial.printf("INFO,MPU6050_RECONNECTED=0x%02X\n", sensorManager.address());
      }
    }
    delay(1);
    return;
  }

  Measurement measurement;
  if (sensorManager.update(measurement)) {
    const ClassificationResult result = classifier.update(measurement);
    const uint32_t sequence = ++telemetrySequence;
    printSerialTelemetry(measurement, result);
    mqttManager.enqueueTelemetry(
        sequence, measurement, result, sensorManager.isOnline(), sensorManager.address());
    webServerManager.broadcastTelemetry(
        sequence, measurement, result, sensorManager.isOnline(), sensorManager.address());
  }

  // Nhường CPU cho Wi-Fi stack mà không làm chậm lịch lấy mẫu đáng kể.
  delay(0);
}
