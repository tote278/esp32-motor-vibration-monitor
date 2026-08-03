#include <Arduino.h>

#include <string.h>

#include "config.h"
#include "telemetry_types.h"
#include "vibration_classifier.h"

namespace {
ClassifierConfig config;
VibrationClassifier classifier(config);
uint16_t checksPassed = 0;
uint16_t checksFailed = 0;
uint32_t lastHeartbeatMs = 0;

Measurement makeMeasurement(const float rpm, const float rmsTotal) {
  Measurement measurement;
  measurement.rpm = rpm;
  measurement.rmsTotal = rmsTotal;
  return measurement;
}

void check(const char* name, const bool pass) {
  Serial.printf("TEST,%s,[%s]\n", name, pass ? "PASS" : "FAIL");
  if (pass) {
    checksPassed++;
  } else {
    checksFailed++;
  }
}

void runStateMachineSmoke() {
  classifier.reset();

  ClassificationResult result =
      classifier.update(makeMeasurement(0.0f, 0.05f));
  check("STOPPED_STATE", result.state == MotorState::STOPPED);
  check("STOPPED_SCORE", result.healthScore >= 95);
  check("STOPPED_REASON",
        strcmp(result.reasonCode, "MOTOR_STOPPED") == 0);

  result = classifier.update(makeMeasurement(200.0f, 1.0f));
  check("SAFE_STATE_AT_200_RPM", result.state == MotorState::SAFE);
  check("SAFE_SCORE_RANGE",
        result.healthScore >= 76 && result.healthScore <= 94);

  result = classifier.update(makeMeasurement(325.0f, 1.0f));
  check("STRONG_PERSISTENCE_WINDOW_1",
        result.state != MotorState::STRONG);
  result = classifier.update(makeMeasurement(325.0f, 1.0f));
  check("STRONG_PERSISTENCE_WINDOW_2",
        result.state != MotorState::STRONG);
  result = classifier.update(makeMeasurement(325.0f, 1.0f));
  check("STRONG_AFTER_3_WINDOWS",
        result.state == MotorState::STRONG);
  check("STRONG_REASON",
        strcmp(result.reasonCode, "RPM_ABOVE_STRONG_THRESHOLD") == 0);

  result = classifier.update(makeMeasurement(500.0f, 1.0f));
  check("DANGER_IMMEDIATE_AT_500_RPM",
        result.state == MotorState::DANGER);
  check("DANGER_REASON",
        strcmp(result.reasonCode, "RPM_ABOVE_DANGER_THRESHOLD") == 0);

  for (uint8_t window = 1; window <= 4; ++window) {
    result = classifier.update(makeMeasurement(200.0f, 1.0f));
    char name[48];
    snprintf(name, sizeof(name), "DANGER_RECOVERY_HOLD_WINDOW_%u", window);
    check(name, result.state == MotorState::DANGER);
  }
  result = classifier.update(makeMeasurement(200.0f, 1.0f));
  check("DANGER_RECOVERY_AFTER_5_WINDOWS",
        result.state == MotorState::SAFE);

  classifier.reset();
  result = classifier.update(makeMeasurement(200.0f, 11.2f));
  check("RMS_DANGER_PERSISTENCE_WINDOW_1",
        result.state != MotorState::DANGER);
  result = classifier.update(makeMeasurement(200.0f, 11.2f));
  check("RMS_DANGER_AFTER_2_WINDOWS",
        result.state == MotorState::DANGER);
  check("RMS_DANGER_REASON",
        strcmp(result.reasonCode, "RMS_ABOVE_DANGER_THRESHOLD") == 0);

  const bool overallPass = checksFailed == 0;
  Serial.println("===== P5 SUMMARY =====");
  Serial.printf("Checks passed: %u\n", checksPassed);
  Serial.printf("Checks failed: %u\n", checksFailed);
  Serial.printf("Overall P5:   [%s]\n", overallPass ? "PASS" : "FAIL");
  Serial.printf("SMOKE,P5,%s,passed=%u,failed=%u\n",
                overallPass ? "PASS" : "FAIL",
                checksPassed,
                checksFailed);
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(700);
  Serial.println();
  Serial.println("===== P5: VIBRATION CLASSIFIER =====");
  runStateMachineSmoke();
  lastHeartbeatMs = millis();
}

void loop() {
  if (millis() - lastHeartbeatMs >= 5000) {
    lastHeartbeatMs = millis();
    Serial.printf("HEARTBEAT,P5,uptime_ms=%lu,state=%s\n",
                  static_cast<unsigned long>(lastHeartbeatMs),
                  motorStateToString(classifier.currentState()));
  }
  delay(1);
}
