/*
 * TankSync Sensor Data Structure and Utilities
 */

#ifndef TANKSYNC_SENSOR_H
#define TANKSYNC_SENSOR_H

#include <Arduino.h>

// Sensor data structure
struct SensorData {
  float distance;              // Distance from sensor to water (cm)
  float waterLevel;            // Water level from bottom (cm)
  float waterPercentage;       // Water percentage (0-100%)
  float batteryVoltage;        // Battery voltage (V)
  float batteryPercentage;     // Battery remaining (%)
  float solarVoltage;          // Solar panel voltage (V)
  bool isCharging;             // Solar charging active
  float temperature;           // Water temperature (if sensor available)
  uint8_t sensorStatus;        // Sensor status (OK/ERROR/TIMEOUT)
  unsigned long lastReadTime;  // Timestamp of last reading
  float rssi;                  // Signal strength from LoRa
  uint16_t snr;                // Signal-to-noise ratio
};

// Sensor status codes
enum SensorStatus {
  SENSOR_OK = 0,
  SENSOR_ERROR = 1,
  SENSOR_TIMEOUT = 2,
  SENSOR_OUT_OF_RANGE = 3,
  SENSOR_INVALID = 4
};

// Utility functions
class SensorUtils {
public:
  static float calculateWaterPercentage(float distance, float tankHeight) {
    if (distance < 0 || distance > tankHeight) {
      return -1.0; // Error
    }
    float waterLevel = tankHeight - distance;
    return (waterLevel / tankHeight) * 100.0;
  }
  
  static bool isValidReading(float distance, float minDist, float maxDist) {
    return (distance >= minDist) && (distance <= maxDist);
  }
  
  static float filterReading(float newReading, float previousReading, float alpha = 0.7) {
    // Exponential moving average filter
    if (previousReading < 0) {
      return newReading; // First reading
    }
    return (alpha * newReading) + ((1.0 - alpha) * previousReading);
  }
  
  static String getStatusString(uint8_t status) {
    switch(status) {
      case SENSOR_OK: return "OK";
      case SENSOR_ERROR: return "ERROR";
      case SENSOR_TIMEOUT: return "TIMEOUT";
      case SENSOR_OUT_OF_RANGE: return "OUT_OF_RANGE";
      case SENSOR_INVALID: return "INVALID";
      default: return "UNKNOWN";
    }
  }
};

#endif // TANKSYNC_SENSOR_H
