#pragma once

#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFiClient.h>

#include "telemetry_types.h"

class MqttManager {
 public:
  MqttManager();

  void begin();
  void enqueueTelemetry(uint32_t sequence,
                        const Measurement& measurement,
                        const ClassificationResult& classification,
                        bool sensorOnline,
                        uint8_t sensorAddress);

  bool connected() const { return connected_; }
  int state() const { return clientState_; }
  uint32_t reconnectCount() const { return reconnectCount_; }
  uint32_t publishedPackets() const { return publishedPackets_; }
  uint32_t publishedBytes() const { return publishedBytes_; }
  uint32_t droppedFrames() const { return droppedFrames_; }
  const char* brokerAddress() const { return MQTT_BROKER_HOST; }

 private:
  struct TelemetryFrame {
    uint32_t sequence = 0;
    Measurement measurement;
    MotorState state = MotorState::STOPPED;
    MotorState rawState = MotorState::STOPPED;
    uint8_t healthScore = 100;
    char reasonCode[64] = {0};
    char message[128] = {0};
    char recommendation[160] = {0};
    bool sensorOnline = false;
    uint8_t sensorAddress = 0;
  };

  static MqttManager* instance_;
  static void taskRouter(void* parameter);
  static void callbackRouter(char* topic, byte* payload, unsigned int length);

  void taskLoop();
  bool connectBroker();
  void publishStatus(bool online, const char* reason, bool retained);
  void publishTelemetryFrame(const TelemetryFrame& frame);
  void publishStateEvent(const TelemetryFrame& frame);
  void handleCommand(char* topic, byte* payload, unsigned int length);
  void publishResponse(const char* requestId,
                       const char* command,
                       bool ok,
                       const char* message);

  WiFiClient networkClient_;
  PubSubClient client_;
  QueueHandle_t queue_ = nullptr;
  TaskHandle_t taskHandle_ = nullptr;

  volatile bool connected_ = false;
  volatile int clientState_ = -4;
  volatile uint32_t reconnectCount_ = 0;
  volatile uint32_t publishedPackets_ = 0;
  volatile uint32_t publishedBytes_ = 0;
  volatile uint32_t droppedFrames_ = 0;

  uint32_t lastReconnectAttemptMs_ = 0;
  uint32_t lastStatusPublishMs_ = 0;
  MotorState lastEventState_ = MotorState::STOPPED;
  bool hasEventState_ = false;
};
