#include <Arduino.h>
#include <Wire.h>

namespace {
constexpr uint8_t LED_PIN = 2;
constexpr uint8_t SDA_PIN = 21;
constexpr uint8_t SCL_PIN = 22;
constexpr uint8_t ENCODER_A_PIN = 32;
constexpr uint8_t ENCODER_B_PIN = 33;
constexpr uint32_t MIN_FREE_HEAP_BYTES = 200000;
constexpr uint8_t MAX_I2C_ADDRESSES = 127;

uint8_t foundAddresses[MAX_I2C_ADDRESSES]{};
uint8_t foundCount = 0;
bool esp32Pass = false;
bool i2cPass = false;
bool encoderPass = false;
uint32_t lastHeartbeatMs = 0;
uint32_t lastHeapReportMs = 0;
bool heartbeatState = false;

const char* logicLevel(const int value) {
  return value == HIGH ? "HIGH" : "LOW";
}

void blinkLed(const uint8_t times, const uint32_t onMs, const uint32_t offMs) {
  for (uint8_t i = 0; i < times; ++i) {
    digitalWrite(LED_PIN, HIGH);
    delay(onMs);
    digitalWrite(LED_PIN, LOW);
    delay(offMs);
  }
}

void printHexAddress(const uint8_t address) {
  Serial.print("0x");
  if (address < 0x10) Serial.print('0');
  Serial.print(address, HEX);
}

void printFoundDevices() {
  if (foundCount == 0) {
    Serial.print("none");
    return;
  }

  for (uint8_t i = 0; i < foundCount; ++i) {
    if (i > 0) Serial.print(", ");
    printHexAddress(foundAddresses[i]);
  }
}

void scanI2cBus() {
  foundCount = 0;
  i2cPass = false;
  Serial.println("--- I2C scan 0x01-0x7F ---");

  for (uint8_t address = 0x01; address <= 0x7F; ++address) {
    Wire.beginTransmission(address);
    const uint8_t error = Wire.endTransmission();
    if (error == 0) {
      if (foundCount < MAX_I2C_ADDRESSES) {
        foundAddresses[foundCount++] = address;
      }
      Serial.print("I2C device found at ");
      printHexAddress(address);
      Serial.println();
      if (address == 0x68 || address == 0x69) i2cPass = true;
    } else if (error == 4) {
      Serial.print("I2C unknown error at ");
      printHexAddress(address);
      Serial.println();
    }
  }
}

void checkEncoderGpio() {
  pinMode(ENCODER_A_PIN, INPUT_PULLUP);
  pinMode(ENCODER_B_PIN, INPUT_PULLUP);
  encoderPass = true;

  Serial.println("--- Encoder GPIO samples ---");
  for (uint8_t i = 0; i < 10; ++i) {
    const int a = digitalRead(ENCODER_A_PIN);
    const int b = digitalRead(ENCODER_B_PIN);
    encoderPass = encoderPass &&
                  (a == LOW || a == HIGH) &&
                  (b == LOW || b == HIGH);
    Serial.printf("GPIO_SAMPLE,%u,A=%s,B=%s\n",
                  static_cast<unsigned int>(i + 1),
                  logicLevel(a),
                  logicLevel(b));
    delay(50);
  }
}

void printSummary() {
  const int finalA = digitalRead(ENCODER_A_PIN);
  const int finalB = digitalRead(ENCODER_B_PIN);
  const bool overallPass = esp32Pass && i2cPass && encoderPass;

  Serial.println("===== P1 SUMMARY =====");
  Serial.printf("ESP32:        [%s]\n", esp32Pass ? "PASS" : "FAIL");
  Serial.printf("I2C Bus:      [%s] - Found devices: ",
                i2cPass ? "PASS" : "FAIL");
  printFoundDevices();
  Serial.println();
  Serial.printf("Encoder GPIO: [%s] - A=%s, B=%s\n",
                encoderPass ? "PASS" : "FAIL",
                logicLevel(finalA),
                logicLevel(finalB));
  Serial.printf("Overall:      [%s]\n", overallPass ? "PASS" : "FAIL");
  Serial.printf("SMOKE,P1,%s,heap=%lu,i2c=%s,encoder=%s\n",
                overallPass ? "PASS" : "FAIL",
                static_cast<unsigned long>(ESP.getFreeHeap()),
                i2cPass ? "PASS" : "FAIL",
                encoderPass ? "PASS" : "FAIL");
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(700);

  Serial.println();
  Serial.println("===== P1: HARDWARE POWER CHECK =====");
  Serial.println("Firmware: P1-HW-CHECK v1.0");

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  const uint32_t freeHeap = ESP.getFreeHeap();
  const uint32_t flashSize = ESP.getFlashChipSize();
  const uint32_t cpuMhz = ESP.getCpuFreqMHz();
  const char* chipModel = ESP.getChipModel();

  Serial.printf("Chip model: %s\n", chipModel);
  Serial.printf("CPU frequency: %lu MHz\n", static_cast<unsigned long>(cpuMhz));
  Serial.printf("Free heap: %lu bytes\n", static_cast<unsigned long>(freeHeap));
  Serial.printf("Flash size: %lu bytes\n", static_cast<unsigned long>(flashSize));

  esp32Pass = chipModel != nullptr && chipModel[0] != '\0' &&
              cpuMhz > 0 && flashSize > 0 &&
              freeHeap > MIN_FREE_HEAP_BYTES;

  Serial.println("LED alive check: 3 fast blinks");
  blinkLed(3, 100, 100);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);
  scanI2cBus();
  checkEncoderGpio();
  printSummary();

  lastHeartbeatMs = millis();
  lastHeapReportMs = millis();
}

void loop() {
  const uint32_t now = millis();

  if (now - lastHeartbeatMs >= 1000) {
    lastHeartbeatMs = now;
    heartbeatState = !heartbeatState;
    digitalWrite(LED_PIN, heartbeatState ? HIGH : LOW);
  }

  if (now - lastHeapReportMs >= 5000) {
    lastHeapReportMs = now;
    const uint32_t freeHeap = ESP.getFreeHeap();
    Serial.printf("HEARTBEAT,P1,uptime_ms=%lu,freeHeap=%lu,status=%s\n",
                  static_cast<unsigned long>(now),
                  static_cast<unsigned long>(freeHeap),
                  freeHeap > MIN_FREE_HEAP_BYTES ? "PASS" : "FAIL");
  }

  delay(1);
}
