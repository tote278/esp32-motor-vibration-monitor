#include <Arduino.h>

#include <math.h>

#include "config.h"
#include "encoder_manager.h"

namespace {
constexpr uint32_t REPORT_INTERVAL_MS = 1000;
constexpr uint32_t SUMMARY_AFTER_MS = 60000;
constexpr float ACTIVE_RPM_EPSILON = 0.1f;

int32_t previousCount = 0;
uint32_t previousReportMs = 0;
uint32_t testStartMs = 0;
bool summaryPrinted = false;
double rpmSum = 0.0;
float maxRpm = 0.0f;
float minRunningRpm = INFINITY;
uint32_t activeSamples = 0;
uint32_t clockwiseSamples = 0;
uint32_t counterClockwiseSamples = 0;

const char* directionText(const int32_t deltaCount) {
  if (deltaCount > 0) return "CW";
  if (deltaCount < 0) return "CCW";
  return "STOP";
}

void printSummary() {
  const int32_t totalCount = EncoderManager::getCount();
  const float totalRevolutions =
      fabsf(static_cast<float>(totalCount)) / COUNTS_PER_REVOLUTION;
  const float averageRpm =
      activeSamples > 0 ? static_cast<float>(rpmSum / activeSamples) : 0.0f;
  const uint32_t dominantSamples =
      max(clockwiseSamples, counterClockwiseSamples);
  const float directionConsistency =
      activeSamples > 0
          ? static_cast<float>(dominantSamples) * 100.0f / activeSamples
          : 0.0f;
  const char* direction =
      activeSamples == 0
          ? "STOP"
          : (directionConsistency >= 95.0f
                 ? (clockwiseSamples >= counterClockwiseSamples ? "CW" : "CCW")
                 : "MIXED");
  const bool isrFunctional = totalCount != 0 && activeSamples > 0;
  const bool overallPass = isrFunctional && directionConsistency >= 95.0f;

  Serial.println("===== P3 SUMMARY =====");
  Serial.printf("Total Counts:      %ld\n", static_cast<long>(totalCount));
  Serial.printf("Total Revolutions: %.2f\n", totalRevolutions);
  Serial.printf("Average RPM:       %.2f\n", averageRpm);
  Serial.printf("Max RPM:           %.2f\n", maxRpm);
  Serial.printf("Min Running RPM:   %.2f\n",
                isfinite(minRunningRpm) ? minRunningRpm : 0.0f);
  Serial.printf("Direction:         %s (%.1f%% consistent)\n",
                direction,
                directionConsistency);
  Serial.printf("ISR Functional:    [%s]\n",
                isrFunctional ? "PASS" : "FAIL");
  Serial.printf("Overall P3:        [%s]\n",
                overallPass ? "PASS" : "FAIL");
  Serial.printf("SMOKE,P3,%s,count=%ld,revolutions=%.2f,avg_rpm=%.2f,"
                "max_rpm=%.2f,direction=%s,consistency=%.1f\n",
                overallPass ? "PASS" : "FAIL",
                static_cast<long>(totalCount),
                totalRevolutions,
                averageRpm,
                maxRpm,
                direction,
                directionConsistency);
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(700);
  Serial.println();
  Serial.println("===== P3: ENCODER & RPM VERIFICATION =====");

  EncoderManager::begin();
  EncoderManager::resetCount();
  previousCount = EncoderManager::getCount();
  previousReportMs = millis();
  testStartMs = previousReportMs;

  Serial.printf("Encoder initialized. CPR=%.1f (x4 quadrature)\n",
                COUNTS_PER_REVOLUTION);
  Serial.println("Rotate motor shaft manually or apply PWM to test");
  Serial.println("Smoke target: 10 revolutions ~= 1939 counts (+/-5%)");
}

void loop() {
  const uint32_t now = millis();
  if (now - previousReportMs < REPORT_INTERVAL_MS) {
    delay(1);
    return;
  }

  const uint32_t deltaTimeMs = now - previousReportMs;
  const int32_t currentCount = EncoderManager::getCount();
  const int32_t deltaCount = currentCount - previousCount;
  const float deltaTimeSeconds = deltaTimeMs / 1000.0f;
  const float rpm =
      deltaTimeSeconds > 0.0f
          ? fabsf(static_cast<float>(deltaCount)) * 60.0f /
                (COUNTS_PER_REVOLUTION * deltaTimeSeconds)
          : 0.0f;

  Serial.printf("ENC,%lu,%ld,%ld,%.2f,%s\n",
                static_cast<unsigned long>(now),
                static_cast<long>(currentCount),
                static_cast<long>(deltaCount),
                rpm,
                directionText(deltaCount));

  if (rpm > ACTIVE_RPM_EPSILON) {
    rpmSum += rpm;
    maxRpm = max(maxRpm, rpm);
    minRunningRpm = min(minRunningRpm, rpm);
    activeSamples++;
    if (deltaCount > 0) clockwiseSamples++;
    if (deltaCount < 0) counterClockwiseSamples++;
  }

  previousCount = currentCount;
  previousReportMs = now;

  if (!summaryPrinted && now - testStartMs >= SUMMARY_AFTER_MS) {
    summaryPrinted = true;
    printSummary();
  }
}
