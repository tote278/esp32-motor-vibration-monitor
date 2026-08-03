// Shared function module: quadrature encoder acquisition.
#include "encoder_manager.h"
#include "config.h"

namespace {
volatile int32_t g_encoderCount = 0;
volatile uint8_t g_previousState = 0;
portMUX_TYPE g_encoderMux = portMUX_INITIALIZER_UNLOCKED;

DRAM_ATTR const int8_t QUADRATURE_TABLE[16] = {
   0, -1,  1,  0,
   1,  0,  0, -1,
  -1,  0,  0,  1,
   0,  1, -1,  0
};

void IRAM_ATTR encoderISR() {
  const uint8_t stateA = digitalRead(ENCODER_A_PIN);
  const uint8_t stateB = digitalRead(ENCODER_B_PIN);
  const uint8_t currentState = static_cast<uint8_t>((stateA << 1) | stateB);

  portENTER_CRITICAL_ISR(&g_encoderMux);
  const uint8_t tableIndex = static_cast<uint8_t>((g_previousState << 2) | currentState);
  g_encoderCount += QUADRATURE_TABLE[tableIndex];
  g_previousState = currentState;
  portEXIT_CRITICAL_ISR(&g_encoderMux);
}
}  // namespace

namespace EncoderManager {
void begin() {
  pinMode(ENCODER_A_PIN, INPUT_PULLUP);
  pinMode(ENCODER_B_PIN, INPUT_PULLUP);

  g_previousState = static_cast<uint8_t>(
      (digitalRead(ENCODER_A_PIN) << 1) | digitalRead(ENCODER_B_PIN));

  attachInterrupt(digitalPinToInterrupt(ENCODER_A_PIN), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENCODER_B_PIN), encoderISR, CHANGE);
}

int32_t getCount() {
  int32_t snapshot = 0;
  portENTER_CRITICAL(&g_encoderMux);
  snapshot = g_encoderCount;
  portEXIT_CRITICAL(&g_encoderMux);
  return snapshot;
}

void resetCount() {
  portENTER_CRITICAL(&g_encoderMux);
  g_encoderCount = 0;
  portEXIT_CRITICAL(&g_encoderMux);
}
}  // namespace EncoderManager
