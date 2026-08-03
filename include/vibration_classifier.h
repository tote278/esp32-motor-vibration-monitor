#pragma once

#include <Arduino.h>

#include "telemetry_types.h"

class VibrationClassifier {
 public:
  explicit VibrationClassifier(const ClassifierConfig& config = ClassifierConfig{});

  void setConfig(const ClassifierConfig& config);
  const ClassifierConfig& getConfig() const { return config_; }
  ClassificationResult update(const Measurement& measurement);
  void reset();
  MotorState currentState() const { return state_; }

 private:
  MotorState determineRawState(const Measurement& measurement) const;
  uint8_t calculateHealthScore(const Measurement& measurement, MotorState state) const;
  ClassificationResult describe(const Measurement& measurement, MotorState rawState) const;
  MotorState recoveryTarget(const Measurement& measurement) const;

  ClassifierConfig config_;
  MotorState state_ = MotorState::STOPPED;
  uint8_t strongCounter_ = 0;
  uint8_t dangerCounter_ = 0;
  uint8_t recoveryCounter_ = 0;
};
