#pragma once

#include <Arduino.h>
#include "config.h"

enum class MotorState : uint8_t {
  STOPPED = 0,
  SAFE = 1,
  STRONG = 2,
  DANGER = 3
};

inline const char* motorStateToString(const MotorState state) {
  switch (state) {
    case MotorState::STOPPED: return "STOPPED";
    case MotorState::SAFE: return "SAFE";
    case MotorState::STRONG: return "STRONG";
    case MotorState::DANGER: return "DANGER";
    default: return "UNKNOWN";
  }
}

struct Measurement {
  uint32_t espMs = 0;
  float rpm = 0.0f;
  int8_t direction = 0;

  float rmsX = 0.0f;
  float rmsY = 0.0f;
  float rmsZ = 0.0f;
  float rmsTotal = 0.0f;

  float p2pX = 0.0f;
  float p2pY = 0.0f;
  float p2pZ = 0.0f;

  float mpuTemperatureC = NAN;
  uint16_t sampleCount = 0;
  float effectiveSampleRate = 0.0f;
  uint32_t windowDurationMs = 0;
  uint16_t missedSamples = 0;
};

struct ClassifierConfig {
  float rpmStrongEnter = DEFAULT_RPM_STRONG_ENTER;
  float rpmStrongExit = DEFAULT_RPM_STRONG_EXIT;
  float rpmDangerEnter = DEFAULT_RPM_DANGER_ENTER;
  float rpmDangerExit = DEFAULT_RPM_DANGER_EXIT;

  float rmsStrongEnter = DEFAULT_RMS_STRONG_ENTER;
  float rmsStrongExit = DEFAULT_RMS_STRONG_EXIT;
  float rmsDangerEnter = DEFAULT_RMS_DANGER_ENTER;
  float rmsDangerExit = DEFAULT_RMS_DANGER_EXIT;

  float stoppedRpm = DEFAULT_STOPPED_RPM;
  uint8_t strongConfirmWindows = DEFAULT_STRONG_CONFIRM_WINDOWS;
  uint8_t dangerConfirmWindows = DEFAULT_DANGER_CONFIRM_WINDOWS;
  uint8_t recoveryConfirmWindows = DEFAULT_RECOVERY_CONFIRM_WINDOWS;
};

struct ClassificationResult {
  MotorState state = MotorState::STOPPED;
  MotorState rawState = MotorState::STOPPED;
  uint8_t healthScore = 100;
  const char* reasonCode = "MOTOR_STOPPED";
  const char* message = "Motor đang dừng";
  const char* recommendation = "Có thể bắt đầu vận hành khi khu vực cơ khí đã an toàn.";
};
