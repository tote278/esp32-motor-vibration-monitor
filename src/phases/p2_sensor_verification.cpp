#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Arduino.h>
#include <Wire.h>

#include <math.h>

namespace {
constexpr uint8_t SDA_PIN = 21;
constexpr uint8_t SCL_PIN = 22;
constexpr uint8_t WHO_AM_I_REGISTER = 0x75;
constexpr uint8_t CONFIG_REGISTER = 0x1A;
constexpr uint8_t GYRO_CONFIG_REGISTER = 0x1B;
constexpr uint8_t ACCEL_CONFIG_REGISTER = 0x1C;
constexpr uint16_t SAMPLE_COUNT = 200;
constexpr uint32_t SAMPLE_PERIOD_US = 5000;

Adafruit_MPU6050 mpu;
uint8_t sensorAddress = 0;
bool sensorReady = false;
float samplesX[SAMPLE_COUNT]{};
float samplesY[SAMPLE_COUNT]{};
float samplesZ[SAMPLE_COUNT]{};
uint32_t timestampsUs[SAMPLE_COUNT]{};
uint32_t lastContinuousSampleMs = 0;

bool readRegister(const uint8_t address,
                  const uint8_t reg,
                  uint8_t& value) {
  Wire.beginTransmission(address);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(address, static_cast<uint8_t>(1)) != 1) return false;
  value = Wire.read();
  return true;
}

void printRegister(const char* name, const uint8_t value) {
  Serial.printf("%s = 0x%02X\n", name, value);
}

void calculateMeanAndStd(const float* values,
                         const uint16_t count,
                         double& mean,
                         double& stddev) {
  double sum = 0.0;
  for (uint16_t i = 0; i < count; ++i) sum += values[i];
  mean = count > 0 ? sum / static_cast<double>(count) : NAN;

  double squaredDeviationSum = 0.0;
  for (uint16_t i = 0; i < count; ++i) {
    const double deviation = values[i] - mean;
    squaredDeviationSum += deviation * deviation;
  }
  stddev = count > 0
               ? sqrt(squaredDeviationSum / static_cast<double>(count))
               : NAN;
}

void runVerification() {
  uint8_t whoAmI = 0;
  const bool whoRead = readRegister(sensorAddress, WHO_AM_I_REGISTER, whoAmI);
  const bool whoPass = whoRead && whoAmI == 0x68;
  Serial.printf("WHO_AM_I = 0x%02X\n", whoAmI);

  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_44_HZ);
  Serial.println("Accel Range: +-8g, Gyro: +-500dps, DLPF: 44Hz");

  uint8_t accelConfig = 0;
  uint8_t gyroConfig = 0;
  uint8_t dlpfConfig = 0;
  const bool configRead =
      readRegister(sensorAddress, ACCEL_CONFIG_REGISTER, accelConfig) &&
      readRegister(sensorAddress, GYRO_CONFIG_REGISTER, gyroConfig) &&
      readRegister(sensorAddress, CONFIG_REGISTER, dlpfConfig);
  printRegister("ACCEL_CONFIG", accelConfig);
  printRegister("GYRO_CONFIG", gyroConfig);
  printRegister("CONFIG", dlpfConfig);

  const bool configPass = configRead &&
                          (accelConfig & 0x18) == 0x10 &&
                          (gyroConfig & 0x18) == 0x08 &&
                          (dlpfConfig & 0x07) == 0x03;

  uint16_t validSamples = 0;
  uint16_t nanCount = 0;
  uint64_t burstReadTotalUs = 0;
  uint32_t nextSampleUs = micros() + SAMPLE_PERIOD_US;

  for (uint16_t i = 0; i < SAMPLE_COUNT; ++i) {
    while (static_cast<int32_t>(micros() - nextSampleUs) < 0) {
      delayMicroseconds(20);
    }
    timestampsUs[i] = micros();
    nextSampleUs += SAMPLE_PERIOD_US;

    sensors_event_t acceleration;
    sensors_event_t gyroscope;
    sensors_event_t temperature;
    const uint32_t burstStartUs = micros();
    mpu.getEvent(&acceleration, &gyroscope, &temperature);
    burstReadTotalUs += micros() - burstStartUs;

    const float x = acceleration.acceleration.x;
    const float y = acceleration.acceleration.y;
    const float z = acceleration.acceleration.z;
    samplesX[i] = x;
    samplesY[i] = y;
    samplesZ[i] = z;

    if (isfinite(x) && isfinite(y) && isfinite(z)) {
      validSamples++;
    } else {
      nanCount++;
    }

    Serial.printf("SAMPLE,%u,%.4f,%.4f,%.4f,%lu\n",
                  static_cast<unsigned int>(i),
                  x,
                  y,
                  z,
                  static_cast<unsigned long>(timestampsUs[i]));
  }

  double meanX = NAN;
  double meanY = NAN;
  double meanZ = NAN;
  double stdX = NAN;
  double stdY = NAN;
  double stdZ = NAN;
  calculateMeanAndStd(samplesX, SAMPLE_COUNT, meanX, stdX);
  calculateMeanAndStd(samplesY, SAMPLE_COUNT, meanY, stdY);
  calculateMeanAndStd(samplesZ, SAMPLE_COUNT, meanZ, stdZ);

  Serial.printf("STATS,mean_x=%.4f,mean_y=%.4f,mean_z=%.4f\n",
                meanX, meanY, meanZ);
  Serial.printf("STATS,std_x=%.4f,std_y=%.4f,std_z=%.4f\n",
                stdX, stdY, stdZ);

  const bool gravityXPass = fabs(meanX) < 1.0;
  const bool gravityYPass = fabs(meanY) < 1.0;
  const bool gravityZPass = fabs(meanZ - 9.81) < 0.5;
  const double gravityErrorPercent = fabs(meanZ - 9.81) / 9.81 * 100.0;
  Serial.printf("GRAVITY_CHECK: Z_mean=%.4f, expected=9.81, error=%.2f%%\n",
                meanZ, gravityErrorPercent);

  const uint32_t samplingSpanUs =
      timestampsUs[SAMPLE_COUNT - 1] - timestampsUs[0];
  const double effectiveSampleRate =
      samplingSpanUs > 0
          ? static_cast<double>(SAMPLE_COUNT - 1) * 1000000.0 /
                static_cast<double>(samplingSpanUs)
          : 0.0;

  double intervalMeanUs = 0.0;
  for (uint16_t i = 1; i < SAMPLE_COUNT; ++i) {
    intervalMeanUs += timestampsUs[i] - timestampsUs[i - 1];
  }
  intervalMeanUs /= static_cast<double>(SAMPLE_COUNT - 1);

  double jitterSquaredSum = 0.0;
  for (uint16_t i = 1; i < SAMPLE_COUNT; ++i) {
    const double intervalUs = timestampsUs[i] - timestampsUs[i - 1];
    const double deviationUs = intervalUs - intervalMeanUs;
    jitterSquaredSum += deviationUs * deviationUs;
  }
  const double jitterRmsUs =
      sqrt(jitterSquaredSum / static_cast<double>(SAMPLE_COUNT - 1));
  const double burstReadAverageUs =
      static_cast<double>(burstReadTotalUs) / SAMPLE_COUNT;
  const bool timingPass =
      effectiveSampleRate >= 195.0 && effectiveSampleRate <= 205.0;
  const bool dataPass = validSamples == SAMPLE_COUNT && nanCount == 0;

  Serial.printf("TIMING: burst_read_avg=%.0fus, Fs_eff=%.2fHz, jitter_rms=%.1fus\n",
                burstReadAverageUs,
                effectiveSampleRate,
                jitterRmsUs);

  const bool overallPass = whoPass && configPass && dataPass &&
                           gravityXPass && gravityYPass &&
                           gravityZPass && timingPass;
  Serial.println("===== P2 SUMMARY =====");
  Serial.printf("WHO_AM_I:        [%s]\n", whoPass ? "PASS" : "FAIL");
  Serial.printf("Config Verify:   [%s]\n", configPass ? "PASS" : "FAIL");
  Serial.printf("Data Validity:   [%s] - %u/200 valid, %u NaN\n",
                dataPass ? "PASS" : "FAIL",
                validSamples,
                nanCount);
  Serial.printf("Gravity Check X: [%s] - mean=%.4f\n",
                gravityXPass ? "PASS" : "FAIL", meanX);
  Serial.printf("Gravity Check Y: [%s] - mean=%.4f\n",
                gravityYPass ? "PASS" : "FAIL", meanY);
  Serial.printf("Gravity Check Z: [%s] - mean=%.4f, error=%.2f%%\n",
                gravityZPass ? "PASS" : "FAIL",
                meanZ,
                gravityErrorPercent);
  Serial.printf("Timing:          [%s] - Fs_eff=%.2fHz\n",
                timingPass ? "PASS" : "FAIL",
                effectiveSampleRate);
  Serial.printf("Overall P2:      [%s]\n", overallPass ? "PASS" : "FAIL");
  Serial.printf("SMOKE,P2,%s,who=0x%02X,valid=%u,nan=%u,fs=%.2f,z=%.4f\n",
                overallPass ? "PASS" : "FAIL",
                whoAmI,
                validSamples,
                nanCount,
                effectiveSampleRate,
                meanZ);
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(700);
  Serial.println();
  Serial.println("===== P2: I2C SENSOR VERIFICATION =====");

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);

  if (mpu.begin(0x68, &Wire)) {
    sensorAddress = 0x68;
  } else if (mpu.begin(0x69, &Wire)) {
    sensorAddress = 0x69;
  } else {
    Serial.println("FAIL: MPU6050 NOT FOUND");
    Serial.println("SMOKE,P2,FAIL,reason=MPU6050_NOT_FOUND");
    return;
  }

  sensorReady = true;
  Serial.printf("MPU6050 found at 0x%02X\n", sensorAddress);
  runVerification();
}

void loop() {
  if (!sensorReady) {
    delay(1000);
    return;
  }

  const uint32_t now = millis();
  if (now - lastContinuousSampleMs < 500) return;
  lastContinuousSampleMs = now;

  sensors_event_t acceleration;
  sensors_event_t gyroscope;
  sensors_event_t temperature;
  mpu.getEvent(&acceleration, &gyroscope, &temperature);
  Serial.printf("LIVE,P2,%lu,%.4f,%.4f,%.4f,%.2f\n",
                static_cast<unsigned long>(now),
                acceleration.acceleration.x,
                acceleration.acceleration.y,
                acceleration.acceleration.z,
                temperature.temperature);
}
