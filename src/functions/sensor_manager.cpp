// Shared function module: MPU6050 sampling and DSP windowing.
#include "sensor_manager.h"

#include <math.h>

#include "config.h"
#include "encoder_manager.h"

bool SensorManager::begin() {
  Wire.begin(MPU_SDA_PIN, MPU_SCL_PIN);
  Wire.setClock(400000);

  if (mpu_.begin(0x68, &Wire)) {
    address_ = 0x68;
    online_ = true;
  } else if (mpu_.begin(0x69, &Wire)) {
    address_ = 0x69;
    online_ = true;
  } else {
    online_ = false;
    return false;
  }

  mpu_.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu_.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu_.setFilterBandwidth(MPU6050_BAND_44_HZ);

  resetWindow();
  return true;
}

void SensorManager::resetWindow() {
  sumX_ = sumY_ = sumZ_ = 0.0;
  sumSquareX_ = sumSquareY_ = sumSquareZ_ = 0.0;
  sumTemperature_ = 0.0;

  minX_ = minY_ = minZ_ = INFINITY;
  maxX_ = maxY_ = maxZ_ = -INFINITY;

  sampleCount_ = 0;
  missedSamples_ = 0;
  windowStartUs_ = micros();
  nextSampleUs_ = windowStartUs_ + SAMPLE_PERIOD_US;
  encoderCountAtWindowStart_ = EncoderManager::getCount();
}

void SensorManager::readOneSample() {
  sensors_event_t acceleration;
  sensors_event_t gyroscope;
  sensors_event_t temperature;
  mpu_.getEvent(&acceleration, &gyroscope, &temperature);

  const float x = acceleration.acceleration.x;
  const float y = acceleration.acceleration.y;
  const float z = acceleration.acceleration.z;

  if (!isfinite(x) || !isfinite(y) || !isfinite(z)) {
    missedSamples_++;
    return;
  }

  sumX_ += x;
  sumY_ += y;
  sumZ_ += z;
  sumSquareX_ += static_cast<double>(x) * x;
  sumSquareY_ += static_cast<double>(y) * y;
  sumSquareZ_ += static_cast<double>(z) * z;

  if (isfinite(temperature.temperature)) {
    sumTemperature_ += temperature.temperature;
  }

  minX_ = min(minX_, x);
  minY_ = min(minY_, y);
  minZ_ = min(minZ_, z);
  maxX_ = max(maxX_, x);
  maxY_ = max(maxY_, y);
  maxZ_ = max(maxZ_, z);

  sampleCount_++;
}

void SensorManager::finishWindow(Measurement& output) {
  const uint32_t windowEndUs = micros();
  const uint32_t elapsedUs = windowEndUs - windowStartUs_;
  const int32_t currentEncoderCount = EncoderManager::getCount();
  const int32_t deltaCount = currentEncoderCount - encoderCountAtWindowStart_;

  output = Measurement{};
  output.espMs = millis();
  output.direction = deltaCount > 0 ? 1 : (deltaCount < 0 ? -1 : 0);
  output.sampleCount = sampleCount_;
  output.missedSamples = missedSamples_;
  output.windowDurationMs = elapsedUs / 1000UL;

  if (elapsedUs > 0) {
    output.rpm = fabsf(static_cast<float>(deltaCount)) * 60000000.0f /
                 (COUNTS_PER_REVOLUTION * static_cast<float>(elapsedUs));
    output.effectiveSampleRate = static_cast<float>(sampleCount_) * 1000000.0f /
                                 static_cast<float>(elapsedUs);
  }

  if (sampleCount_ == 0) {
    return;
  }

  const double n = static_cast<double>(sampleCount_);
  const double meanX = sumX_ / n;
  const double meanY = sumY_ / n;
  const double meanZ = sumZ_ / n;

  double varianceX = sumSquareX_ / n - meanX * meanX;
  double varianceY = sumSquareY_ / n - meanY * meanY;
  double varianceZ = sumSquareZ_ / n - meanZ * meanZ;

  varianceX = max(0.0, varianceX);
  varianceY = max(0.0, varianceY);
  varianceZ = max(0.0, varianceZ);

  output.rmsX = sqrt(varianceX);
  output.rmsY = sqrt(varianceY);
  output.rmsZ = sqrt(varianceZ);
  output.rmsTotal = sqrt(output.rmsX * output.rmsX +
                         output.rmsY * output.rmsY +
                         output.rmsZ * output.rmsZ);

  output.p2pX = maxX_ - minX_;
  output.p2pY = maxY_ - minY_;
  output.p2pZ = maxZ_ - minZ_;
  output.mpuTemperatureC = static_cast<float>(sumTemperature_ / n);
}

bool SensorManager::update(Measurement& output) {
  if (!online_) {
    return false;
  }

  const uint32_t nowUs = micros();
  if (static_cast<int32_t>(nowUs - nextSampleUs_) < 0) {
    return false;
  }

  const int32_t latenessUs = static_cast<int32_t>(nowUs - nextSampleUs_);
  if (latenessUs > static_cast<int32_t>(3 * SAMPLE_PERIOD_US)) {
    missedSamples_ += static_cast<uint16_t>(latenessUs / SAMPLE_PERIOD_US);
    nextSampleUs_ = nowUs + SAMPLE_PERIOD_US;
  } else {
    nextSampleUs_ += SAMPLE_PERIOD_US;
  }

  readOneSample();

  if (sampleCount_ >= WINDOW_SAMPLES) {
    finishWindow(output);
    resetWindow();
    return true;
  }

  return false;
}
