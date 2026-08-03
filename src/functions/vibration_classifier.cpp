// Shared function module: vibration state classification.
#include "vibration_classifier.h"

#include <math.h>

namespace {
uint8_t saturatingIncrement(uint8_t value) {
  return value < 255 ? static_cast<uint8_t>(value + 1) : value;
}

uint8_t clampScore(int value) {
  if (value < 0) return 0;
  if (value > 100) return 100;
  return static_cast<uint8_t>(value);
}
}  // namespace

VibrationClassifier::VibrationClassifier(const ClassifierConfig& config)
    : config_(config) {}

void VibrationClassifier::setConfig(const ClassifierConfig& config) {
  config_ = config;
  reset();
}

void VibrationClassifier::reset() {
  state_ = MotorState::STOPPED;
  strongCounter_ = 0;
  dangerCounter_ = 0;
  recoveryCounter_ = 0;
}

MotorState VibrationClassifier::determineRawState(const Measurement& m) const {
  if (m.rpm >= config_.rpmDangerEnter || m.rmsTotal >= config_.rmsDangerEnter) {
    return MotorState::DANGER;
  }
  if (m.rpm >= config_.rpmStrongEnter || m.rmsTotal >= config_.rmsStrongEnter) {
    return MotorState::STRONG;
  }
  if (m.rpm < config_.stoppedRpm && m.rmsTotal < config_.rmsStrongExit) {
    return MotorState::STOPPED;
  }
  return MotorState::SAFE;
}

MotorState VibrationClassifier::recoveryTarget(const Measurement& m) const {
  if (m.rpm >= config_.rpmStrongEnter || m.rmsTotal >= config_.rmsStrongEnter) {
    return MotorState::STRONG;
  }
  if (m.rpm < config_.stoppedRpm && m.rmsTotal < config_.rmsStrongExit) {
    return MotorState::STOPPED;
  }
  return MotorState::SAFE;
}

uint8_t VibrationClassifier::calculateHealthScore(
    const Measurement& m, const MotorState state) const {
  const float rpmRatio = config_.rpmDangerEnter > 0.0f
                             ? m.rpm / config_.rpmDangerEnter
                             : 0.0f;
  const float rmsRatio = config_.rmsDangerEnter > 0.0f
                             ? m.rmsTotal / config_.rmsDangerEnter
                             : 0.0f;
  const float severity = max(rpmRatio, rmsRatio);

  int score = 100 - static_cast<int>(severity * 62.0f);
  switch (state) {
    case MotorState::STOPPED:
      score = min(score + 8, 100);
      break;
    case MotorState::SAFE:
      score = min(score, 94);
      score = max(score, 76);
      break;
    case MotorState::STRONG:
      score = min(score, 68);
      score = max(score, 35);
      break;
    case MotorState::DANGER:
      score = min(score, 28);
      break;
  }
  return clampScore(score);
}

ClassificationResult VibrationClassifier::describe(
    const Measurement& m, const MotorState rawState) const {
  ClassificationResult result;
  result.state = state_;
  result.rawState = rawState;
  result.healthScore = calculateHealthScore(m, state_);

  switch (state_) {
    case MotorState::STOPPED:
      result.reasonCode = "MOTOR_STOPPED";
      result.message = "Motor đang dừng";
      result.recommendation = "Kiểm tra vùng quay và bộ gá trước khi tăng tốc motor.";
      break;

    case MotorState::SAFE:
      result.reasonCode = "WITHIN_SAFE_LIMITS";
      result.message = "Hệ thống đang vận hành trong vùng an toàn";
      result.recommendation = "Tiếp tục theo dõi RPM và RMS tổng theo thời gian thực.";
      break;

    case MotorState::STRONG:
      if (m.rpm >= config_.rpmStrongEnter && m.rmsTotal >= config_.rmsStrongEnter) {
        result.reasonCode = "RPM_AND_RMS_STRONG";
        result.message = "RPM và độ rung đều vượt vùng an toàn";
      } else if (m.rpm >= config_.rpmStrongEnter) {
        result.reasonCode = "RPM_ABOVE_STRONG_THRESHOLD";
        result.message = "RPM đã vượt ngưỡng rung mạnh";
      } else {
        result.reasonCode = "RMS_ABOVE_STRONG_THRESHOLD";
        result.message = "RMS tổng đã vượt ngưỡng rung mạnh";
      }
      result.recommendation = "Kiểm tra bộ gá, vật lệch tâm và giảm tốc nếu rung tiếp tục tăng.";
      break;

    case MotorState::DANGER:
      if (m.rpm >= config_.rpmDangerEnter && m.rmsTotal >= config_.rmsDangerEnter) {
        result.reasonCode = "RPM_AND_RMS_DANGER";
        result.message = "RPM và RMS tổng đều ở mức nguy hiểm";
      } else if (m.rpm >= config_.rpmDangerEnter) {
        result.reasonCode = "RPM_ABOVE_DANGER_THRESHOLD";
        result.message = "RPM đã đạt hoặc vượt 500 RPM";
      } else {
        result.reasonCode = "RMS_ABOVE_DANGER_THRESHOLD";
        result.message = "RMS tổng đã vượt ngưỡng nguy hiểm";
      }
      result.recommendation = "Giảm núm PWM hoặc ngắt nguồn motor, sau đó kiểm tra cơ khí.";
      break;
  }
  return result;
}

ClassificationResult VibrationClassifier::update(const Measurement& m) {
  const MotorState rawState = determineRawState(m);

  // Quy tắc yêu cầu của đề tài: từ 500 RPM trở lên chuyển nguy hiểm ngay.
  if (m.rpm >= config_.rpmDangerEnter) {
    state_ = MotorState::DANGER;
    strongCounter_ = dangerCounter_ = recoveryCounter_ = 0;
    return describe(m, rawState);
  }

  if (state_ == MotorState::DANGER) {
    const bool belowExit = m.rpm < config_.rpmDangerExit &&
                           m.rmsTotal < config_.rmsDangerExit;
    recoveryCounter_ = belowExit ? saturatingIncrement(recoveryCounter_) : 0;
    if (recoveryCounter_ >= config_.recoveryConfirmWindows) {
      state_ = recoveryTarget(m);
      recoveryCounter_ = 0;
    }
    return describe(m, rawState);
  }

  if (rawState == MotorState::DANGER) {
    dangerCounter_ = saturatingIncrement(dangerCounter_);
    if (dangerCounter_ >= config_.dangerConfirmWindows) {
      state_ = MotorState::DANGER;
      dangerCounter_ = strongCounter_ = recoveryCounter_ = 0;
    }
    return describe(m, rawState);
  }
  dangerCounter_ = 0;

  if (state_ == MotorState::STRONG) {
    const bool belowExit = m.rpm < config_.rpmStrongExit &&
                           m.rmsTotal < config_.rmsStrongExit;
    recoveryCounter_ = belowExit ? saturatingIncrement(recoveryCounter_) : 0;
    if (recoveryCounter_ >= config_.recoveryConfirmWindows) {
      state_ = recoveryTarget(m);
      recoveryCounter_ = 0;
    }
    return describe(m, rawState);
  }

  if (rawState == MotorState::STRONG) {
    strongCounter_ = saturatingIncrement(strongCounter_);
    if (strongCounter_ >= config_.strongConfirmWindows) {
      state_ = MotorState::STRONG;
      strongCounter_ = recoveryCounter_ = 0;
    }
    return describe(m, rawState);
  }
  strongCounter_ = 0;

  state_ = rawState;
  return describe(m, rawState);
}
