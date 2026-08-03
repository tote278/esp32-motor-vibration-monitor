#pragma once

#include <Arduino.h>

namespace EncoderManager {
void begin();
int32_t getCount();
void resetCount();
}
