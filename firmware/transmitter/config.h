/*
 * TankSync Transmitter Configuration Header
 * Contains all configurable parameters
 */

#ifndef TANKSYNC_CONFIG_H
#define TANKSYNC_CONFIG_H

// ============================================
// SYSTEM CONFIGURATION
// ============================================

// Tank identification
#define TANK_ID "TANK_001"
#define TANK_NAME "Main Water Tank"
#define TANK_HEIGHT 200.0 // Height in cm (configurable)
#define MAX_TANK_HEIGHT 300.0 // Maximum measurement range

// Sensor calibration (adjust based on your setup)
#define CALIBRATION_OFFSET 0.0 // Offset percentage to apply

// ============================================
// POWER MANAGEMENT
// ============================================

#define SLEEP_DURATION 600 // Sleep interval in seconds (10 minutes)
#define VOLTAGE_MONITOR_INTERVAL 3600 // Monitor voltage every hour (seconds)

// Battery thresholds
#define BATTERY_CRITICAL_THRESHOLD 5  // %
#define BATTERY_LOW_THRESHOLD 20      // %
#define BATTERY_MAX_VOLTAGE 8.4       // Volts (2x 18650 cells fully charged)
#define BATTERY_MIN_VOLTAGE 5.4       // Volts (2x 18650 cells depleted)

// ============================================
// LORA COMMUNICATION
// ============================================

#define LORA_FREQUENCY 915000000.0 // 915 MHz (US band)
// For other regions:
// Europe: 868000000.0 (868 MHz)
// Asia: 433000000.0 (433 MHz)

#define LORA_SPREADING_FACTOR 7 // 7-12 (higher = longer range, slower speed)
#define LORA_BANDWIDTH 125000 // 125 kHz
#define LORA_CODING_RATE 5 // 5-8
#define LORA_TX_POWER 17 // dBm (max 20 for ESP32)

#define LORA_RECEIVER_ADDRESS "RX_001" // Address of receiver station

// ============================================
// WIFI & FIREBASE (For future WiFi upload)
// ============================================

#define WIFI_SSID "YOUR_SSID"
#define WIFI_PASSWORD "YOUR_PASSWORD"
#define FIREBASE_HOST "your-project.firebaseio.com"
#define FIREBASE_AUTH "your_firebase_auth_token"

// ============================================
// SENSOR CONFIGURATION
// ============================================

#define SENSOR_TYPE "JSN_SR04T" // Waterproof ultrasonic
#define SENSOR_MAX_DISTANCE 450.0 // cm (sensor specification)
#define SENSOR_MIN_DISTANCE 20.0 // cm
#define SENSOR_READ_RETRY_COUNT 3 // Number of retry readings

// ============================================
// ALERT THRESHOLDS (Configurable via app)
// ============================================

#define WATER_LOW_THRESHOLD 20     // % - Send alert when below
#define WATER_CRITICAL_THRESHOLD 5 // % - Critical alert
#define WATER_HIGH_THRESHOLD 95    // % - Send alert when above
#define WATER_VERY_HIGH_THRESHOLD 99 // % - Critical high alert

#define BATTERY_LOW_ALERT 20       // %
#define BATTERY_CRITICAL_ALERT 5   // %

// ============================================
// DEBUG CONFIGURATION
// ============================================

#define DEBUG_SERIAL_BAUD 115200
#define DEBUG_MODE 1 // 1 = Enabled, 0 = Disabled
#define LOG_LEVEL 3  // 1=Error, 2=Warning, 3=Info, 4=Debug

// ============================================
// ADVANCED PARAMETERS
// ============================================

#define ENABLE_TEMPERATURE_SENSOR 0 // DS18B20 temperature monitoring
#define ENABLE_TILT_SENSOR 0 // Accelerometer for tank tilt detection
#define ENABLE_GPS 0 // GPS module (for vehicle tracking)

// Packet retry policy
#define MAX_TRANSMISSION_RETRIES 3
#define TRANSMISSION_RETRY_DELAY 1000 // milliseconds

// RTC for accurate timestamping
#define USE_RTC 0 // Use DS3231 for offline timestamps

// ============================================
// MEMORY & STORAGE
// ============================================

#define ENABLE_SDCARD 0 // Log data to SD card
#define ENABLE_EEPROM 1 // Store calibration data in EEPROM
#define EEPROM_SIZE 512

// ============================================
// SENSOR DATA STRUCTURE
// ============================================

#define SENSOR_OK 0
#define SENSOR_ERROR 1
#define SENSOR_TIMEOUT 2
#define SENSOR_OUT_OF_RANGE 3

#endif // TANKSYNC_CONFIG_H
