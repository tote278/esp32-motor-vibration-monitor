#pragma once

#include <Arduino.h>
#include "secrets.h"

// ===================== Wi-Fi SoftAP =====================
// SSID có thể công khai; mật khẩu nằm trong include/secrets.h và không được commit.
constexpr char AP_SSID[] = "MOTOR-MONITOR-ESP32";
constexpr uint8_t AP_CHANNEL = 6;
constexpr uint8_t AP_MAX_CLIENTS = 4;

// IP mặc định của dashboard.
constexpr uint8_t AP_IP_1 = 192;
constexpr uint8_t AP_IP_2 = 168;
constexpr uint8_t AP_IP_3 = 4;
constexpr uint8_t AP_IP_4 = 1;

// ===================== Thiết bị ==========================
constexpr char DEVICE_ID[] = "ESP32-MOTOR-01";
constexpr char FIRMWARE_VERSION[] = "4.0.0-softap-mqtt-sql";

// ===================== Chân phần cứng ====================
constexpr uint8_t MPU_SDA_PIN = 21;
constexpr uint8_t MPU_SCL_PIN = 22;
constexpr uint8_t ENCODER_A_PIN = 32;
constexpr uint8_t ENCODER_B_PIN = 33;

// Encoder GA25-370 đã hiệu chuẩn, giải mã quadrature x4.
constexpr float COUNTS_PER_REVOLUTION = 193.9f;

// ===================== Lấy mẫu ===========================
constexpr uint16_t SAMPLE_RATE_HZ = 200;
constexpr uint32_t SAMPLE_PERIOD_US = 1000000UL / SAMPLE_RATE_HZ;
constexpr uint16_t WINDOW_SAMPLES = 200;

// ===================== Web server ========================
constexpr uint16_t HTTP_PORT = 80;
constexpr uint16_t WEBSOCKET_PORT = 81;
constexpr uint32_t CLIENT_STALE_TIMEOUT_MS = 5000;


// ===================== MQTT =============================
// Laptop đang chạy Mosquitto và kết nối vào Wi-Fi SoftAP của ESP32.
constexpr char MQTT_BROKER_HOST[] = "192.168.4.2";
constexpr uint8_t MQTT_BROKER_IP_1 = 192;
constexpr uint8_t MQTT_BROKER_IP_2 = 168;
constexpr uint8_t MQTT_BROKER_IP_3 = 4;
constexpr uint8_t MQTT_BROKER_IP_4 = 2;
constexpr uint16_t MQTT_BROKER_PORT = 1883;

constexpr char MQTT_CLIENT_ID_PREFIX[] = "ESP32-MOTOR-01";
constexpr char MQTT_TOPIC_TELEMETRY[] = "factory/lab/ESP32-MOTOR-01/telemetry";
constexpr char MQTT_TOPIC_STATUS[] = "factory/lab/ESP32-MOTOR-01/status";
constexpr char MQTT_TOPIC_EVENT[] = "factory/lab/ESP32-MOTOR-01/event";
constexpr char MQTT_TOPIC_COMMAND[] = "factory/lab/ESP32-MOTOR-01/command";
constexpr char MQTT_TOPIC_RESPONSE[] = "factory/lab/ESP32-MOTOR-01/response";

constexpr uint32_t MQTT_RECONNECT_INTERVAL_MS = 5000;
constexpr uint32_t MQTT_STATUS_INTERVAL_MS = 30000;
constexpr uint16_t MQTT_BUFFER_SIZE = 3072;
constexpr uint16_t MQTT_KEEPALIVE_SECONDS = 20;
constexpr uint16_t MQTT_SOCKET_TIMEOUT_SECONDS = 2;
constexpr uint8_t MQTT_QUEUE_LENGTH = 6;
constexpr uint16_t MQTT_TASK_STACK_SIZE = 8192;
constexpr UBaseType_t MQTT_TASK_PRIORITY = 1;
constexpr BaseType_t MQTT_TASK_CORE = 0;

// ===================== Ngưỡng mặc định ===================
// Được hiệu chuẩn từ dữ liệu thực của mô hình hiện tại.
constexpr float DEFAULT_RPM_STRONG_ENTER = 325.0f;
constexpr float DEFAULT_RPM_STRONG_EXIT = 310.0f;
constexpr float DEFAULT_RPM_DANGER_ENTER = 500.0f;
constexpr float DEFAULT_RPM_DANGER_EXIT = 480.0f;

constexpr float DEFAULT_RMS_STRONG_ENTER = 2.6f;
constexpr float DEFAULT_RMS_STRONG_EXIT = 2.3f;
constexpr float DEFAULT_RMS_DANGER_ENTER = 11.2f;
constexpr float DEFAULT_RMS_DANGER_EXIT = 10.5f;

constexpr float DEFAULT_STOPPED_RPM = 10.0f;
constexpr uint8_t DEFAULT_STRONG_CONFIRM_WINDOWS = 3;
constexpr uint8_t DEFAULT_DANGER_CONFIRM_WINDOWS = 2;
constexpr uint8_t DEFAULT_RECOVERY_CONFIRM_WINDOWS = 5;
