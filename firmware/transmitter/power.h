/*
 * TankSync Power Management Module
 */

#ifndef TANKSYNC_POWER_H
#define TANKSYNC_POWER_H

#include <Arduino.h>

// Power statistics structure
struct PowerStats {
  float batteryVoltage;        // Current voltage (V)
  float solarVoltage;          // Solar panel voltage (V)
  float batteryPercentage;     // Battery charge level (%)
  float currentDraw;           // Current draw (mA)
  float averagePower;          // Average power consumption (mW)
  unsigned long uptime;        // System uptime (seconds)
  uint32_t totalCycles;        // Total measurement cycles
  float estimatedBatteryLife;  // Days remaining
  bool isCharging;             // Solar charging active
};

// Power management utility class
class PowerManagement {
public:
  // Battery chemistry constants
  static constexpr float BATTERY_MAX_VOLTAGE = 8.4;   // 2x 18650 @ 4.2V each
  static constexpr float BATTERY_MIN_VOLTAGE = 5.4;   // 2x 18650 @ 2.7V each
  static constexpr float BATTERY_NOMINAL_VOLTAGE = 7.4; // 2x 18650 @ 3.7V each
  static constexpr float BATTERY_CAPACITY_MAH = 2600;  // Standard 18650 capacity
  
  // Calculate battery percentage from voltage
  static float calculateBatteryPercentage(float voltage) {
    if (voltage >= BATTERY_MAX_VOLTAGE) return 100.0;
    if (voltage <= BATTERY_MIN_VOLTAGE) return 0.0;
    
    float percentage = ((voltage - BATTERY_MIN_VOLTAGE) / 
                       (BATTERY_MAX_VOLTAGE - BATTERY_MIN_VOLTAGE)) * 100.0;
    return constrain(percentage, 0.0, 100.0);
  }
  
  // Calculate remaining battery life
  static float estimateBatteryLifeDays(float percentage, float avgCurrentMa, 
                                        float capacity = BATTERY_CAPACITY_MAH) {
    if (avgCurrentMa <= 0) return 0;
    
    float availableCapacity = (percentage / 100.0) * capacity;
    float hoursRemaining = availableCapacity / avgCurrentMa;
    float daysRemaining = hoursRemaining / 24.0;
    
    return daysRemaining;
  }
  
  // Check if battery needs charging soon
  static bool isBatteryLow(float percentage, float threshold = 20.0) {
    return percentage < threshold;
  }
  
  // Check if battery is critical
  static bool isBatteryCritical(float percentage, float threshold = 5.0) {
    return percentage < threshold;
  }
  
  // Determine charging status
  static bool isCharging(float solarVoltage, float threshold = 3.0) {
    return solarVoltage > threshold;
  }
  
  // Get battery health status string
  static String getBatteryHealthStatus(float percentage) {
    if (percentage >= 80) return "Excellent";
    if (percentage >= 60) return "Good";
    if (percentage >= 40) return "Fair";
    if (percentage >= 20) return "Low";
    return "Critical";
  }
};

// Sleep mode configuration
class SleepMode {
public:
  // Sleep durations (seconds)
  static const uint32_t SLEEP_10MIN = 600;
  static const uint32_t SLEEP_30MIN = 1800;
  static const uint32_t SLEEP_1HOUR = 3600;
  static const uint32_t SLEEP_4HOUR = 14400;
  
  // Calculate cycles per day
  static uint32_t cyclesPerDay(uint32_t sleepDuration) {
    return (24 * 3600) / sleepDuration;
  }
  
  // Estimate daily energy consumption
  // energyPerCycle in mAh, returns mAh per day
  static float dailyEnergyConsumption(uint32_t sleepDuration, 
                                      float energyPerCycle) {
    uint32_t cycles = cyclesPerDay(sleepDuration);
    return cycles * energyPerCycle;
  }
};

// Power consumption profiling
class PowerProfile {
public:
  // Typical power consumption (mA)
  static constexpr float ESP32_IDLE = 0.01;      // Deep sleep
  static constexpr float ESP32_ACTIVE = 80.0;    // Active processing
  static constexpr float SENSOR_ACTIVE = 15.0;   // Ultrasonic sensor
  static constexpr float LORA_IDLE = 0.1;        // LoRa sleep mode
  static constexpr float LORA_TX = 120.0;        // LoRa transmission
  static constexpr float LORA_RX = 11.0;         // LoRa reception
  static constexpr float LED_ON = 20.0;          // Status LED
  
  // Calculate cycle energy consumption
  static float calculateCycleEnergy(uint32_t measurementTimeMs = 2000,
                                   uint32_t transmissionTimeMs = 5000,
                                   uint32_t sleepTimeMs = 593000) {
    // Measurement phase
    float measurementEnergy = (measurementTimeMs / 1000.0) * 
                             (ESP32_ACTIVE + SENSOR_ACTIVE + LED_ON) / 1000.0;
    
    // Transmission phase
    float transmissionEnergy = (transmissionTimeMs / 1000.0) * 
                              (ESP32_ACTIVE + LORA_TX) / 1000.0;
    
    // Sleep phase
    float sleepEnergy = (sleepTimeMs / 1000.0) * ESP32_IDLE / 1000.0;
    
    return measurementEnergy + transmissionEnergy + sleepEnergy;
  }
};

#endif // TANKSYNC_POWER_H
