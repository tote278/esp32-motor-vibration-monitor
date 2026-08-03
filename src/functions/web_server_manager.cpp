// Shared function module: HTTP, WebSocket, and dashboard services.
#include "web_server_manager.h"

#include <ArduinoJson.h>
#include <ESP.h>

#include "config.h"
#include "web_assets.h"

WebServerManager* WebServerManager::instance_ = nullptr;

WebServerManager::WebServerManager()
    : httpServer_(HTTP_PORT), webSocket_(WEBSOCKET_PORT) {}

void WebServerManager::begin(ClassifierConfig* config,
                             ConfigUpdateCallback configUpdateCallback) {
  config_ = config;
  configUpdateCallback_ = configUpdateCallback;
  instance_ = this;

  registerRoutes();
  httpServer_.begin();

  webSocket_.begin();
  webSocket_.onEvent(webSocketEventRouter);
  webSocket_.enableHeartbeat(15000, 3000, 2);

  Serial.printf("INFO,HTTP_SERVER=http://%s:%u\n",
                WiFi.softAPIP().toString().c_str(), HTTP_PORT);
  Serial.printf("INFO,WEBSOCKET=ws://%s:%u/\n",
                WiFi.softAPIP().toString().c_str(), WEBSOCKET_PORT);
}

void WebServerManager::registerRoutes() {
  httpServer_.on("/", HTTP_GET, [this]() {
    httpServer_.sendHeader("Cache-Control", "no-store");
    httpServer_.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
  });

  httpServer_.on("/styles.css", HTTP_GET, [this]() {
    httpServer_.sendHeader("Cache-Control", "public, max-age=3600");
    httpServer_.send_P(200, "text/css; charset=utf-8", STYLES_CSS);
  });

  httpServer_.on("/app.js", HTTP_GET, [this]() {
    httpServer_.sendHeader("Cache-Control", "no-store");
    httpServer_.send_P(200, "application/javascript; charset=utf-8", APP_JS);
  });

  httpServer_.on("/favicon.ico", HTTP_GET, [this]() {
    httpServer_.send(204);
  });

  httpServer_.on("/api/status", HTTP_GET, [this]() { handleGetStatus(); });
  httpServer_.on("/api/network", HTTP_GET, [this]() { handleGetNetwork(); });
  httpServer_.on("/api/config", HTTP_GET, [this]() { handleGetConfig(); });
  httpServer_.on("/api/config", HTTP_POST, [this]() { handlePostConfig(); });
  httpServer_.on("/api/restart", HTTP_POST, [this]() { handleRestart(); });
  httpServer_.on("/api/reset-counters", HTTP_POST,
                 [this]() { handleResetCounters(); });

  httpServer_.onNotFound([this]() {
    if (httpServer_.uri().startsWith("/api/")) {
      sendJson(404, "{\"ok\":false,\"error\":\"API_NOT_FOUND\"}");
      return;
    }
    httpServer_.sendHeader("Location", "/", true);
    httpServer_.send(302, "text/plain", "");
  });
}

void WebServerManager::loop() {
  httpServer_.handleClient();
  webSocket_.loop();

  if (restartRequested_ && millis() - restartRequestedAtMs_ >= 600) {
    ESP.restart();
  }
}

void WebServerManager::webSocketEventRouter(uint8_t clientNumber,
                                            WStype_t type,
                                            uint8_t* payload,
                                            size_t length) {
  if (instance_ != nullptr) {
    instance_->handleWebSocketEvent(clientNumber, type, payload, length);
  }
}

void WebServerManager::handleWebSocketEvent(uint8_t clientNumber,
                                            WStype_t type,
                                            uint8_t* payload,
                                            size_t length) {
  switch (type) {
    case WStype_CONNECTED: {
      webSocketClients_++;
      reconnectCount_++;
      StaticJsonDocument<256> doc;
      doc["type"] = "hello";
      doc["deviceId"] = DEVICE_ID;
      doc["firmware"] = FIRMWARE_VERSION;
      doc["espMs"] = millis();
      String response;
      serializeJson(doc, response);
      webSocket_.sendTXT(clientNumber, response);
      if (!lastTelemetryJson_.isEmpty()) {
        webSocket_.sendTXT(clientNumber, lastTelemetryJson_);
      }
      sendConfigToWebSocket(clientNumber);
      break;
    }

    case WStype_DISCONNECTED:
      if (webSocketClients_ > 0) webSocketClients_--;
      break;

    case WStype_TEXT: {
      StaticJsonDocument<384> request;
      const DeserializationError error = deserializeJson(request, payload, length);
      if (error) return;

      const char* messageType = request["type"] | "";
      if (strcmp(messageType, "ping") == 0) {
        StaticJsonDocument<256> responseDoc;
        responseDoc["type"] = "pong";
        responseDoc["clientTs"] = request["clientTs"].as<uint64_t>();
        responseDoc["espMs"] = millis();
        String response;
        serializeJson(responseDoc, response);
        webSocket_.sendTXT(clientNumber, response);
      } else if (strcmp(messageType, "getConfig") == 0) {
        sendConfigToWebSocket(clientNumber);
      }
      break;
    }

    default:
      break;
  }
}

void WebServerManager::broadcastTelemetry(
    const uint32_t sequence,
    const Measurement& m,
    const ClassificationResult& classification,
    const bool sensorOnline,
    const uint8_t sensorAddress) {
  StaticJsonDocument<2816> doc;
  doc["type"] = "telemetry";
  doc["schemaVersion"] = "1.0";
  doc["deviceId"] = DEVICE_ID;
  doc["sequence"] = sequence;
  doc["espMs"] = m.espMs;
  doc["rpm"] = m.rpm;
  doc["direction"] = m.direction;

  JsonObject vibration = doc.createNestedObject("vibration");
  vibration["rmsX"] = m.rmsX;
  vibration["rmsY"] = m.rmsY;
  vibration["rmsZ"] = m.rmsZ;
  vibration["resultantRms"] = m.rmsTotal;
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
  sensor["online"] = sensorOnline;
  sensor["name"] = "MPU6050";
  sensor["bus"] = "I2C";
  char addressText[7];
  snprintf(addressText, sizeof(addressText), "0x%02X", sensorAddress);
  sensor["address"] = addressText;
  if (isfinite(m.mpuTemperatureC)) {
    sensor["temperatureC"] = m.mpuTemperatureC;
  } else {
    sensor["temperatureC"] = nullptr;
  }

  JsonObject network = doc.createNestedObject("network");
  network["mode"] = "SOFT_AP";
  network["ssid"] = AP_SSID;
  network["ip"] = WiFi.softAPIP().toString();
  network["wifiClients"] = WiFi.softAPgetStationNum();
  network["webSocketClients"] = webSocketClients_;
  network["packetsSent"] = packetsSent_ + 1;
  network["bytesSent"] = bytesSent_;
  network["reconnectCount"] = reconnectCount_;
  network["mqttConnected"] = mqttConnected_;
  network["mqttBroker"] = mqttBrokerAddress_;
  network["mqttState"] = mqttClientState_;
  network["mqttReconnectCount"] = mqttReconnectCount_;
  network["mqttPublishedPackets"] = mqttPublishedPackets_;
  network["mqttPublishedBytes"] = mqttPublishedBytes_;
  network["mqttDroppedFrames"] = mqttDroppedFrames_;

  JsonObject system = doc.createNestedObject("system");
  system["uptimeSeconds"] = millis() / 1000UL;
  system["freeHeap"] = ESP.getFreeHeap();
  system["minFreeHeap"] = ESP.getMinFreeHeap();
  system["cpuMHz"] = ESP.getCpuFreqMHz();
  system["chipModel"] = ESP.getChipModel();
  system["firmware"] = FIRMWARE_VERSION;

  JsonObject health = doc.createNestedObject("health");
  health["state"] = motorStateToString(classification.state);
  health["rawState"] = motorStateToString(classification.rawState);
  health["score"] = classification.healthScore;
  health["reason"] = classification.reasonCode;
  health["message"] = classification.message;
  health["recommendation"] = classification.recommendation;

  String payload;
  payload.reserve(1900);
  serializeJson(doc, payload);

  lastTelemetryJson_ = payload;
  webSocket_.broadcastTXT(payload);
  packetsSent_++;
  bytesSent_ += payload.length();
}

void WebServerManager::updateMqttStatus(
    const bool connected,
    const int clientState,
    const uint32_t reconnectCount,
    const uint32_t publishedPackets,
    const uint32_t publishedBytes,
    const uint32_t droppedFrames,
    const char* brokerAddress) {
  mqttConnected_ = connected;
  mqttClientState_ = clientState;
  mqttReconnectCount_ = reconnectCount;
  mqttPublishedPackets_ = publishedPackets;
  mqttPublishedBytes_ = publishedBytes;
  mqttDroppedFrames_ = droppedFrames;
  mqttBrokerAddress_ = brokerAddress != nullptr ? brokerAddress : "--";
}

String WebServerManager::buildConfigJson() const {
  StaticJsonDocument<1024> doc;
  doc["ok"] = true;
  doc["deviceId"] = DEVICE_ID;

  if (config_ != nullptr) {
    JsonObject thresholds = doc.createNestedObject("thresholds");
    thresholds["rpmStrongEnter"] = config_->rpmStrongEnter;
    thresholds["rpmStrongExit"] = config_->rpmStrongExit;
    thresholds["rpmDangerEnter"] = config_->rpmDangerEnter;
    thresholds["rpmDangerExit"] = config_->rpmDangerExit;
    thresholds["rmsStrongEnter"] = config_->rmsStrongEnter;
    thresholds["rmsStrongExit"] = config_->rmsStrongExit;
    thresholds["rmsDangerEnter"] = config_->rmsDangerEnter;
    thresholds["rmsDangerExit"] = config_->rmsDangerExit;
    thresholds["stoppedRpm"] = config_->stoppedRpm;

    JsonObject persistence = doc.createNestedObject("persistence");
    persistence["strongConfirmWindows"] = config_->strongConfirmWindows;
    persistence["dangerConfirmWindows"] = config_->dangerConfirmWindows;
    persistence["recoveryConfirmWindows"] = config_->recoveryConfirmWindows;
  }

  JsonObject sampling = doc.createNestedObject("sampling");
  sampling["sampleRateHz"] = SAMPLE_RATE_HZ;
  sampling["windowSamples"] = WINDOW_SAMPLES;

  String output;
  serializeJson(doc, output);
  return output;
}

String WebServerManager::buildNetworkJson() const {
  StaticJsonDocument<1024> doc;
  doc["ok"] = true;
  doc["mode"] = "SOFT_AP";
  doc["ssid"] = AP_SSID;
  doc["ip"] = WiFi.softAPIP().toString();
  doc["channel"] = AP_CHANNEL;
  doc["wifiClients"] = WiFi.softAPgetStationNum();
  doc["webSocketClients"] = webSocketClients_;
  doc["packetsSent"] = packetsSent_;
  doc["bytesSent"] = bytesSent_;
  doc["reconnectCount"] = reconnectCount_;
  doc["mqttConnected"] = mqttConnected_;
  doc["mqttBroker"] = mqttBrokerAddress_;
  doc["mqttState"] = mqttClientState_;
  doc["mqttReconnectCount"] = mqttReconnectCount_;
  doc["mqttPublishedPackets"] = mqttPublishedPackets_;
  doc["mqttPublishedBytes"] = mqttPublishedBytes_;
  doc["mqttDroppedFrames"] = mqttDroppedFrames_;
  doc["uptimeSeconds"] = millis() / 1000UL;
  doc["freeHeap"] = ESP.getFreeHeap();

  String output;
  serializeJson(doc, output);
  return output;
}

void WebServerManager::handleGetConfig() {
  sendJson(200, buildConfigJson());
}

void WebServerManager::handlePostConfig() {
  if (config_ == nullptr || configUpdateCallback_ == nullptr) {
    sendJson(503, "{\"ok\":false,\"error\":\"CONFIG_SERVICE_UNAVAILABLE\"}");
    return;
  }

  StaticJsonDocument<1024> doc;
  const DeserializationError error = deserializeJson(doc, httpServer_.arg("plain"));
  if (error) {
    sendJson(400, "{\"ok\":false,\"error\":\"INVALID_JSON\"}");
    return;
  }

  ClassifierConfig proposed = *config_;
  JsonObject thresholds = doc["thresholds"];
  if (!thresholds.isNull()) {
    proposed.rpmStrongEnter = thresholds["rpmStrongEnter"] | proposed.rpmStrongEnter;
    proposed.rpmStrongExit = thresholds["rpmStrongExit"] | proposed.rpmStrongExit;
    proposed.rpmDangerEnter = thresholds["rpmDangerEnter"] | proposed.rpmDangerEnter;
    proposed.rpmDangerExit = thresholds["rpmDangerExit"] | proposed.rpmDangerExit;
    proposed.rmsStrongEnter = thresholds["rmsStrongEnter"] | proposed.rmsStrongEnter;
    proposed.rmsStrongExit = thresholds["rmsStrongExit"] | proposed.rmsStrongExit;
    proposed.rmsDangerEnter = thresholds["rmsDangerEnter"] | proposed.rmsDangerEnter;
    proposed.rmsDangerExit = thresholds["rmsDangerExit"] | proposed.rmsDangerExit;
    proposed.stoppedRpm = thresholds["stoppedRpm"] | proposed.stoppedRpm;
  }

  JsonObject persistence = doc["persistence"];
  if (!persistence.isNull()) {
    proposed.strongConfirmWindows = persistence["strongConfirmWindows"] |
                                     proposed.strongConfirmWindows;
    proposed.dangerConfirmWindows = persistence["dangerConfirmWindows"] |
                                     proposed.dangerConfirmWindows;
    proposed.recoveryConfirmWindows = persistence["recoveryConfirmWindows"] |
                                       proposed.recoveryConfirmWindows;
  }

  String validationError;
  if (!configUpdateCallback_(proposed, validationError)) {
    StaticJsonDocument<384> response;
    response["ok"] = false;
    response["error"] = validationError;
    String output;
    serializeJson(response, output);
    sendJson(422, output);
    return;
  }

  *config_ = proposed;
  sendJson(200, buildConfigJson());
}

void WebServerManager::handleGetStatus() {
  if (lastTelemetryJson_.isEmpty()) {
    StaticJsonDocument<384> doc;
    doc["type"] = "booting";
    doc["deviceId"] = DEVICE_ID;
    doc["message"] = "Đang chờ cửa sổ dữ liệu đầu tiên";
    doc["espMs"] = millis();
    String output;
    serializeJson(doc, output);
    sendJson(200, output);
    return;
  }
  sendJson(200, lastTelemetryJson_);
}

void WebServerManager::handleGetNetwork() {
  sendJson(200, buildNetworkJson());
}

void WebServerManager::handleRestart() {
  restartRequested_ = true;
  restartRequestedAtMs_ = millis();
  sendJson(202, "{\"ok\":true,\"message\":\"ESP32 sẽ khởi động lại\"}");
}

void WebServerManager::handleResetCounters() {
  packetsSent_ = 0;
  bytesSent_ = 0;
  reconnectCount_ = 0;
  sendJson(200, "{\"ok\":true}");
}

void WebServerManager::sendConfigToWebSocket(uint8_t clientNumber) {
  StaticJsonDocument<1200> envelope;
  envelope["type"] = "config";
  JsonObject configObject = envelope.createNestedObject("config");
  if (config_ != nullptr) {
    configObject["rpmStrongEnter"] = config_->rpmStrongEnter;
    configObject["rpmStrongExit"] = config_->rpmStrongExit;
    configObject["rpmDangerEnter"] = config_->rpmDangerEnter;
    configObject["rpmDangerExit"] = config_->rpmDangerExit;
    configObject["rmsStrongEnter"] = config_->rmsStrongEnter;
    configObject["rmsStrongExit"] = config_->rmsStrongExit;
    configObject["rmsDangerEnter"] = config_->rmsDangerEnter;
    configObject["rmsDangerExit"] = config_->rmsDangerExit;
    configObject["stoppedRpm"] = config_->stoppedRpm;
    configObject["strongConfirmWindows"] = config_->strongConfirmWindows;
    configObject["dangerConfirmWindows"] = config_->dangerConfirmWindows;
    configObject["recoveryConfirmWindows"] = config_->recoveryConfirmWindows;
  }
  String output;
  serializeJson(envelope, output);
  webSocket_.sendTXT(clientNumber, output);
}

void WebServerManager::sendJson(int statusCode, const String& json) {
  httpServer_.sendHeader("Cache-Control", "no-store");
  httpServer_.sendHeader("X-Content-Type-Options", "nosniff");
  httpServer_.send(statusCode, "application/json; charset=utf-8", json);
}
