#pragma once

#include <Arduino.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <WiFi.h>

#include "telemetry_types.h"

using ConfigUpdateCallback = bool (*)(const ClassifierConfig& config, String& errorMessage);

class WebServerManager {
 public:
  WebServerManager();

  void begin(ClassifierConfig* config, ConfigUpdateCallback configUpdateCallback);
  void loop();

  void broadcastTelemetry(uint32_t sequence,
                          const Measurement& measurement,
                          const ClassificationResult& classification,
                          bool sensorOnline,
                          uint8_t sensorAddress);

  void updateMqttStatus(bool connected,
                        int clientState,
                        uint32_t reconnectCount,
                        uint32_t publishedPackets,
                        uint32_t publishedBytes,
                        uint32_t droppedFrames,
                        const char* brokerAddress);

  uint32_t packetsSent() const { return packetsSent_; }
  uint64_t bytesSent() const { return bytesSent_; }
  uint16_t webSocketClients() const { return webSocketClients_; }
  uint32_t reconnectCount() const { return reconnectCount_; }

 private:
  static WebServerManager* instance_;
  static void webSocketEventRouter(uint8_t clientNumber,
                                   WStype_t type,
                                   uint8_t* payload,
                                   size_t length);

  void handleWebSocketEvent(uint8_t clientNumber,
                            WStype_t type,
                            uint8_t* payload,
                            size_t length);
  void registerRoutes();
  void handleGetConfig();
  void handlePostConfig();
  void handleGetStatus();
  void handleGetNetwork();
  void handleRestart();
  void handleResetCounters();
  void sendConfigToWebSocket(uint8_t clientNumber);
  String buildConfigJson() const;
  String buildNetworkJson() const;
  void sendJson(int statusCode, const String& json);

  WebServer httpServer_;
  WebSocketsServer webSocket_;
  ClassifierConfig* config_ = nullptr;
  ConfigUpdateCallback configUpdateCallback_ = nullptr;

  String lastTelemetryJson_;
  uint32_t packetsSent_ = 0;
  uint64_t bytesSent_ = 0;
  uint16_t webSocketClients_ = 0;
  uint32_t reconnectCount_ = 0;
  bool mqttConnected_ = false;
  int mqttClientState_ = -4;
  uint32_t mqttReconnectCount_ = 0;
  uint32_t mqttPublishedPackets_ = 0;
  uint32_t mqttPublishedBytes_ = 0;
  uint32_t mqttDroppedFrames_ = 0;
  String mqttBrokerAddress_ = "--";

  bool restartRequested_ = false;
  uint32_t restartRequestedAtMs_ = 0;
};
