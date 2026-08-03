#include <Arduino.h>

#include <math.h>

#include "encoder_manager.h"
#include "sensor_manager.h"
#include "telemetry_types.h"

namespace {
constexpr uint32_t TEST_DURATION_MS = 5UL * 60UL * 1000UL;
constexpr float MIN_SAMPLE_RATE_HZ = 190.0f;
constexpr float MAX_SAMPLE_RATE_HZ = 210.0f;
constexpr float STOPPED_RMS_LIMIT = 0.5f;
constexpr float STOPPED_RPM_LIMIT = 10.0f;

SensorManager sensorManager;
bool sensorReady = false;
uint32_t sequence = 0;
uint32_t testStartMs = 0;
uint32_t validWindows = 0;
uint32_t invalidWindows = 0;
uint32_t stoppedWindows = 0;
uint32_t movingWindows = 0;
uint32_t totalMissedSamples = 0;
float stoppedRmsSum = 0.0f;
float maxMovingRms = 0.0f;
bool summaryPrinted = false;

void printWindow(const Measurement& m) {
  Serial.printf(
      "WINDOW,%lu,%lu,%.2f,%d,%.6f,%.6f,%.6f,%.6f,"
      "%.6f,%.6f,%.6f,%u,%.2f,%u,%lu,%.1f\n",
      static_cast<unsigned long>(sequence),
      static_cast<unsigned long>(m.espMs),
      m.rpm,
      m.direction,
      m.rmsX,
      m.rmsY,
      m.rmsZ,
      m.rmsTotal,
      m.p2pX,
      m.p2pY,
      m.p2pZ,
      m.sampleCount,
      m.effectiveSampleRate,
      m.missedSamples,
      static_cast<unsigned long>(m.windowDurationMs),
      m.mpuTemperatureC);
}

void evaluateWindow(const Measurement& m) {
  const bool countPass = m.sampleCount == 200;
  const bool ratePass = m.effectiveSampleRate >= MIN_SAMPLE_RATE_HZ &&
                        m.effectiveSampleRate <= MAX_SAMPLE_RATE_HZ;
  const bool missedPass = m.missedSamples == 0;
  const bool finitePass = isfinite(m.rmsX) && isfinite(m.rmsY) &&
                          isfinite(m.rmsZ) && isfinite(m.rmsTotal) &&
                          isfinite(m.p2pX) && isfinite(m.p2pY) &&
                          isfinite(m.p2pZ);
  const bool windowPass =
      countPass && ratePass && missedPass && finitePass;

  if (windowPass) {
    validWindows++;
  } else {
    invalidWindows++;
  }
  totalMissedSamples += m.missedSamples;

  if (m.rpm < STOPPED_RPM_LIMIT) {
    stoppedWindows++;
    stoppedRmsSum += m.rmsTotal;
  } else {
    movingWindows++;
    maxMovingRms = max(maxMovingRms, m.rmsTotal);
  }

  Serial.printf("SMOKE,P4,WINDOW,%s,seq=%lu,count=%u,fs=%.2f,missed=%u,"
                "rms=%.6f,rpm=%.2f\n",
                windowPass ? "PASS" : "FAIL",
                static_cast<unsigned long>(sequence),
                m.sampleCount,
                m.effectiveSampleRate,
                m.missedSamples,
                m.rmsTotal,
                m.rpm);
}

void printSummary() {
  const float stoppedRmsAverage =
      stoppedWindows > 0 ? stoppedRmsSum / stoppedWindows : NAN;
  const bool timingPass = validWindows >= 295 && invalidWindows == 0 &&
                          totalMissedSamples == 0;
  const bool stoppedPass =
      stoppedWindows > 0 && stoppedRmsAverage <= STOPPED_RMS_LIMIT;
  const bool responseObserved =
      movingWindows > 0 && maxMovingRms > stoppedRmsAverage;
  const bool overallPass = timingPass && stoppedPass && responseObserved;

  Serial.println("===== P4 SUMMARY =====");
  Serial.printf("Valid windows:       %lu\n",
                static_cast<unsigned long>(validWindows));
  Serial.printf("Invalid windows:     %lu\n",
                static_cast<unsigned long>(invalidWindows));
  Serial.printf("Missed samples:      %lu\n",
                static_cast<unsigned long>(totalMissedSamples));
  Serial.printf("Stopped RMS average: %.6f\n", stoppedRmsAverage);
  Serial.printf("Max moving RMS:      %.6f\n", maxMovingRms);
  Serial.printf("Timing/Window:       [%s]\n", timingPass ? "PASS" : "FAIL");
  Serial.printf("Stopped baseline:    [%s]\n", stoppedPass ? "PASS" : "FAIL");
  Serial.printf("Dynamic response:    [%s]\n",
                responseObserved ? "PASS" : "FAIL");
  Serial.printf("Overall P4:          [%s]\n",
                overallPass ? "PASS" : "FAIL");
  Serial.printf("SMOKE,P4,%s,valid_windows=%lu,invalid_windows=%lu,"
                "missed=%lu,stopped_rms=%.6f,max_moving_rms=%.6f\n",
                overallPass ? "PASS" : "FAIL",
                static_cast<unsigned long>(validWindows),
                static_cast<unsigned long>(invalidWindows),
                static_cast<unsigned long>(totalMissedSamples),
                stoppedRmsAverage,
                maxMovingRms);
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(700);
  Serial.println();
  Serial.println("===== P4: DSP FEATURE EXTRACTION =====");

  EncoderManager::begin();
  sensorReady = sensorManager.begin();
  if (!sensorReady) {
    Serial.println("FAIL: MPU6050 NOT FOUND");
    Serial.println("SMOKE,P4,FAIL,reason=MPU6050_NOT_FOUND");
    return;
  }

  testStartMs = millis();
  Serial.printf("MPU6050 found at 0x%02X\n", sensorManager.address());
  Serial.println("Test duration: 5 minutes");
}

void loop() {
  if (!sensorReady) {
    delay(1000);
    return;
  }

  Measurement measurement;
  if (sensorManager.update(measurement)) {
    sequence++;
    printWindow(measurement);
    evaluateWindow(measurement);
  }

  if (!summaryPrinted && millis() - testStartMs >= TEST_DURATION_MS) {
    summaryPrinted = true;
    printSummary();
  }

  delay(0);
}
