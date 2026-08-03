// Shared function module: queued MQTT transport.
#include "mqtt_manager.h"

#include <ArduinoJson.h>
#include <ESP.h>
#include <WiFi.h>

#include "config.h"

MqttManager* MqttManager::instance_ = nullptr;

MqttManager::MqttManager() : client_(networkClient_) {}

void MqttManager::begin() {
  instance_ = this;
  queue_ = xQueueCreate(MQTT_QUEUE_LENGTH, sizeof(TelemetryFrame));
  if (queue_ == nullptr) {
    Serial.println("ERROR,MQTT_QUEUE_CREATE_FAILED");
    return;
  }

  const IPAddress brokerIp(MQTT_BROKER_IP_1,
                           MQTT_BROKER_IP_2,
                           MQTT_BROKER_IP_3,
                           MQTT_BROKER_IP_4);
  client_.setServer(brokerIp, MQTT_BROKER_PORT);
  client_.setCallback(callbackRouter);
  client_.setBufferSize(MQTT_BUFFER_SIZE);
  client_.setKeepAlive(MQTT_KEEPALIVE_SECONDS);
  client_.setSocketTimeout(MQTT_SOCKET_TIMEOUT_SECONDS);

  const BaseType_t created = xTaskCreatePinnedToCore(
      taskRouter,
      "mqtt-task",
      MQTT_TASK_STACK_SIZE,
      this,
      MQTT_TASK_PRIORITY,
      &taskHandle_,
      MQTT_TASK_CORE);

  if (created != pdPASS) {
    taskHandle_ = nullptr;
    Serial.println("ERROR,MQTT_TASK_CREATE_FAILED");
    return;
  }

  Serial.printf("INFO,MQTT_BROKER=%s:%u\n", MQTT_BROKER_HOST, MQTT_BROKER_PORT);
  Serial.printf("INFO,MQTT_TELEMETRY_TOPIC=%s\n", MQTT_TOPIC_TELEMETRY);
}

void MqttManager::enqueueTelemetry(
    const uint32_t sequence,
    const Measurement& measurement,
    const ClassificationResult& classification,
    const bool sensorOnline,
    const uint8_t sensorAddress) {
  if (queue_ == nullptr) return;

  TelemetryFrame frame;
  frame.sequence = sequence;
  frame.measurement = measurement;
  frame.state = classification.state;
  frame.rawState = classification.rawState;
  frame.healthScore = classification.healthScore;
  strlcpy(frame.reasonCode,
          classification.reasonCode != nullptr ? classification.reasonCode : "UNKNOWN",
          sizeof(frame.reasonCode));
  strlcpy(frame.message,
          classification.message != nullptr ? classification.message : "",
          sizeof(frame.message));
  strlcpy(frame.recommendation,
          classification.recommendation != nullptr ? classification.recommendation : "",
          sizeof(frame.recommendation));
  frame.sensorOnline = sensorOnline;
  frame.sensorAddress = sensorAddress;

  if (xQueueSend(queue_, &frame, 0) != pdTRUE) {
    TelemetryFrame discarded;
    xQueueReceive(queue_, &discarded, 0);
    if (xQueueSend(queue_, &frame, 0) != pdTRUE) {
      droppedFrames_++;
      return;
    }
    droppedFrames_++;
  }
}

void MqttManager::taskRouter(void* parameter) {
  auto* manager = static_cast<MqttManager*>(parameter);
  manager->taskLoop();
}

void MqttManager::callbackRouter(char* topic,
                                 byte* payload,
                                 unsigned int length) {
  if (instance_ != nullptr) {
    instance_->handleCommand(topic, payload, length);
  }
}

void MqttManager::taskLoop() {
  for (;;) {
    if (!client_.connected()) {
      connected_ = false;
      clientState_ = client_.state();

      const uint32_t now = millis();
      if (now - lastReconnectAttemptMs_ >= MQTT_RECONNECT_INTERVAL_MS) {
        lastReconnectAttemptMs_ = now;
        connectBroker();
      }
    } else {
      connected_ = true;
      clientState_ = client_.state();
      client_.loop();

      const uint32_t now = millis();
      if (now - lastStatusPublishMs_ >= MQTT_STATUS_INTERVAL_MS) {
        publishStatus(true, "HEARTBEAT", true);
        lastStatusPublishMs_ = now;
      }

      TelemetryFrame frame;
      while (xQueueReceive(queue_, &frame, 0) == pdTRUE) {
        publishTelemetryFrame(frame);
        if (!hasEventState_ || frame.state != lastEventState_) {
          publishStateEvent(frame);
          lastEventState_ = frame.state;
          hasEventState_ = true;
        }
      }
    }

    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

bool MqttManager::connectBroker() {
  char clientId[48];
  const uint64_t chipId = ESP.getEfuseMac();
  snprintf(clientId,
           sizeof(clientId),
           "%s-%04X",
           MQTT_CLIENT_ID_PREFIX,
           static_cast<unsigned int>(chipId & 0xFFFF));

  StaticJsonDocument<256> willDoc;
  willDoc["schemaVersion"] = "1.0";
  willDoc["deviceId"] = DEVICE_ID;
  willDoc["online"] = false;
  willDoc["reason"] = "MQTT_CONNECTION_LOST";
  String willPayload;
  serializeJson(willDoc, willPayload);

  Serial.printf("INFO,MQTT_CONNECTING=%s:%u\n", MQTT_BROKER_HOST, MQTT_BROKER_PORT);
  const bool ok = client_.connect(clientId,
                                  MQTT_TOPIC_STATUS,
                                  1,
                                  true,
                                  willPayload.c_str());
  clientState_ = client_.state();

  if (!ok) {
    connected_ = false;
    Serial.printf("WARN,MQTT_CONNECT_FAILED,state=%d\n", clientState_);
    return false;
  }

  connected_ = true;
  reconnectCount_++;
  lastStatusPublishMs_ = millis();
  client_.subscribe(MQTT_TOPIC_COMMAND, 1);
  publishStatus(true, "CONNECTED", true);
  Serial.println("INFO,MQTT_CONNECTED");
  return true;
}

void MqttManager::publishStatus(const bool online,
                                const char* reason,
                                const bool retained) {
  if (!client_.connected()) return;

  StaticJsonDocument<640> doc;
  doc["schemaVersion"] = "1.0";
  doc["deviceId"] = DEVICE_ID;
  doc["online"] = online;
  doc["reason"] = reason;
  doc["espMs"] = millis();
  doc["firmware"] = FIRMWARE_VERSION;
  doc["ip"] = WiFi.softAPIP().toString();
  doc["wifiClients"] = WiFi.softAPgetStationNum();
  doc["uptimeSeconds"] = millis() / 1000UL;
  doc["freeHeap"] = ESP.getFreeHeap();
  doc["mqttReconnectCount"] = reconnectCount_;

  String payload;
  payload.reserve(420);
  serializeJson(doc, payload);
  if (client_.publish(MQTT_TOPIC_STATUS, payload.c_str(), retained)) {
    publishedPackets_++;
    publishedBytes_ += payload.length();
  }
}

void MqttManager::publishTelemetryFrame(const TelemetryFrame& frame) {
  if (!client_.connected()) return;

  const Measurement& m = frame.measurement;
  StaticJsonDocument<2304> doc;
  doc["schemaVersion"] = "1.0";
  doc["deviceId"] = DEVICE_ID;
  doc["sequence"] = frame.sequence;
  doc["deviceMs"] = m.espMs;
  doc["rpm"] = m.rpm;
  doc["direction"] = m.direction;

  JsonObject vibration = doc.createNestedObject("vibration");
  vibration["rmsX"] = m.rmsX;
  vibration["rmsY"] = m.rmsY;
  vibration["rmsZ"] = m.rmsZ;
  vibration["rmsTotal"] = m.rmsTotal;
  vibration["p2pX"] = m.p2pX;
  vibration["p2pY"] = m.p2pY;
  vibration["p2pZ"] = m.p2pZ;
  vibration["unit"] = "m/s2";

  JsonObject sampling = doc.createNestedObject("sampling");
  sampling["sampleCount"] = m.sampleCount;
  sampling["effectiveRate"] = m.effectiveSampleRate;
  sampling["windowMs"] = m.windowDurationMs;
  sampling["missedSamples"] = m.missedSamples;

  JsonObject sensor = doc.createNestedObject("sensor");
  sensor["online"] = frame.sensorOnline;
  sensor["name"] = "MPU6050";
  sensor["bus"] = "I2C";
  char addressText[7];
  snprintf(addressText, sizeof(addressText), "0x%02X", frame.sensorAddress);
  sensor["address"] = addressText;
  if (isfinite(m.mpuTemperatureC)) {
    sensor["temperatureC"] = m.mpuTemperatureC;
  } else {
    sensor["temperatureC"] = nullptr;
  }

  JsonObject health = doc.createNestedObject("health");
  health["state"] = motorStateToString(frame.state);
  health["rawState"] = motorStateToString(frame.rawState);
  health["score"] = frame.healthScore;
  health["reason"] = frame.reasonCode;
  health["message"] = frame.message;
  health["recommendation"] = frame.recommendation;

  JsonObject network = doc.createNestedObject("network");
  network["mode"] = "SOFT_AP";
  network["esp32Ip"] = WiFi.softAPIP().toString();
  network["brokerIp"] = MQTT_BROKER_HOST;
  network["wifiClients"] = WiFi.softAPgetStationNum();
  network["mqttConnected"] = client_.connected();
  network["mqttReconnectCount"] = reconnectCount_;

  JsonObject system = doc.createNestedObject("system");
  system["uptimeSeconds"] = millis() / 1000UL;
  system["freeHeap"] = ESP.getFreeHeap();
  system["firmware"] = FIRMWARE_VERSION;

  String payload;
  payload.reserve(1900);
  serializeJson(doc, payload);

  if (client_.publish(MQTT_TOPIC_TELEMETRY, payload.c_str(), false)) {
    publishedPackets_++;
    publishedBytes_ += payload.length();
  } else {
    droppedFrames_++;
  }
}

void MqttManager::publishStateEvent(const TelemetryFrame& frame) {
  if (!client_.connected()) return;

  StaticJsonDocument<768> doc;
  doc["schemaVersion"] = "1.0";
  doc["deviceId"] = DEVICE_ID;
  doc["sequence"] = frame.sequence;
  doc["deviceMs"] = frame.measurement.espMs;
  doc["eventType"] = "STATE_CHANGED";
  doc["state"] = motorStateToString(frame.state);
  doc["reason"] = frame.reasonCode;
  doc["message"] = frame.message;
  doc["recommendation"] = frame.recommendation;
  doc["rpm"] = frame.measurement.rpm;
  doc["rmsTotal"] = frame.measurement.rmsTotal;

  String payload;
  payload.reserve(620);
  serializeJson(doc, payload);
  if (client_.publish(MQTT_TOPIC_EVENT, payload.c_str(), false)) {
    publishedPackets_++;
    publishedBytes_ += payload.length();
  }
}

void MqttManager::handleCommand(char* topic,
                                byte* payload,
                                const unsigned int length) {
  if (strcmp(topic, MQTT_TOPIC_COMMAND) != 0) return;

  StaticJsonDocument<512> request;
  const DeserializationError error = deserializeJson(request, payload, length);
  if (error) {
    publishResponse("", "UNKNOWN", false, "INVALID_JSON");
    return;
  }

  const char* command = request["command"] | "";
  const char* requestId = request["requestId"] | "";

  if (strcmp(command, "PING") == 0) {
    publishResponse(requestId, command, true, "PONG");
  } else if (strcmp(command, "GET_STATUS") == 0) {
    publishStatus(true, "COMMAND_GET_STATUS", true);
    publishResponse(requestId, command, true, "STATUS_PUBLISHED");
  } else {
    publishResponse(requestId, command, false, "UNSUPPORTED_COMMAND");
  }
}

void MqttManager::publishResponse(const char* requestId,
                                  const char* command,
                                  const bool ok,
                                  const char* message) {
  if (!client_.connected()) return;

  StaticJsonDocument<384> doc;
  doc["schemaVersion"] = "1.0";
  doc["deviceId"] = DEVICE_ID;
  doc["requestId"] = requestId;
  doc["command"] = command;
  doc["ok"] = ok;
  doc["message"] = message;
  doc["espMs"] = millis();

  String payload;
  serializeJson(doc, payload);
  if (client_.publish(MQTT_TOPIC_RESPONSE, payload.c_str(), false)) {
    publishedPackets_++;
    publishedBytes_ += payload.length();
  }
}
