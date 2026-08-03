#pragma once

#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Arduino.h>
#include <Wire.h>

#include "telemetry_types.h"

class SensorManager {
 public:
  bool begin();
  bool update(Measurement& output);

  bool isOnline() const { return online_; }
  uint8_t address() const { return address_; }

 private:
  void resetWindow();
  void readOneSample();
  void finishWindow(Measurement& output);

  Adafruit_MPU6050 mpu_;
  bool online_ = false;
  uint8_t address_ = 0;

  double sumX_ = 0.0;
  double sumY_ = 0.0;
  double sumZ_ = 0.0;
  double sumSquareX_ = 0.0;
  double sumSquareY_ = 0.0;
  double sumSquareZ_ = 0.0;
  double sumTemperature_ = 0.0;

  float minX_ = INFINITY;
  float minY_ = INFINITY;
  float minZ_ = INFINITY;
  float maxX_ = -INFINITY;
  float maxY_ = -INFINITY;
  float maxZ_ = -INFINITY;

  uint16_t sampleCount_ = 0;
  uint16_t missedSamples_ = 0;
  uint32_t nextSampleUs_ = 0;
  uint32_t windowStartUs_ = 0;
  int32_t encoderCountAtWindowStart_ = 0;
};
