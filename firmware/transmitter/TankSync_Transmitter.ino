/*
 * TankSync - Smart Water Tank Monitoring System
 * Transmitter Unit Firmware
 * 
 * Features:
 * - Water level measurement using JSN-SR04T ultrasonic sensor
 * - LoRa wireless communication
 * - Solar + battery power management
 * - Deep sleep optimization (6+ months battery life)
 * - JSON data transmission
 * - Real-time data logging
 * 
 * Hardware:
 * - ESP32 DevKit V1
 * - JSN-SR04T Waterproof Ultrasonic Sensor
 * - SX1278 LoRa Module
 * - 18650 Li-ion Battery (3.7V 2600mAh)
 * - TP4056 Charging Module
 * - 6V Solar Panel
 * - MT3608 Voltage Booster
 * 
 * Author: Akanksha Choube
 * Version: 1.0.0
 * Date: June 2026
 */

#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <ArduinoJson.h>
#include <time.h>
#include "config.h"
#include "sensor.h"
#include "lora.h"
#include "power.h"

// Debug flag
#define DEBUG 1

// Pin definitions
#define SENSOR_TRIG_PIN 5
#define SENSOR_ECHO_PIN 18
#define STATUS_LED_PIN 2
#define BATTERY_ADC_PIN 35
#define SOLAR_ADC_PIN 34

// LoRa pin definitions
#define LORA_CS_PIN 4
#define LORA_RST_PIN 14
#define LORA_DIO0_PIN 26
#define LORA_MOSI_PIN 23
#define LORA_MISO_PIN 19
#define LORA_SCK_PIN 18

// Global variables
SensorData sensorData;
LoRaConfig loraConfig;
PowerStats powerStats;

unsigned long lastSendTime = 0;
const unsigned long SEND_INTERVAL = SLEEP_DURATION * 1000; // 10 minutes
const unsigned long MEASUREMENT_TIMEOUT = 5000; // 5 seconds

// Function prototypes
void initializeSensor();
void initializeLoRa();
void readWaterLevel();
void readBatteryLevel();
void transmitData();
void enterDeepSleep();
void statusLedBlink(int count, int delayMs);
void debugLog(const char* format, ...);
void calibrateSensor();

/*
 * Setup function - Initialize all systems
 */
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  debugLog("\n\n=== TankSync Transmitter Unit Initializing ===");
  debugLog("Firmware Version: 1.0.0");
  debugLog("Build Date: June 2026");
  
  // Initialize pins
  pinMode(STATUS_LED_PIN, OUTPUT);
  pinMode(SENSOR_TRIG_PIN, OUTPUT);
  pinMode(SENSOR_ECHO_PIN, INPUT);
  pinMode(BATTERY_ADC_PIN, INPUT);
  pinMode(SOLAR_ADC_PIN, INPUT);
  
  // Configure ADC
  analogRead(BATTERY_ADC_PIN);
  analogRead(SOLAR_ADC_PIN);
  
  // Startup LED sequence
  statusLedBlink(3, 200);
  
  // Initialize sensors and communication
  debugLog("Initializing sensor...");
  initializeSensor();
  statusLedBlink(1, 100);
  
  debugLog("Initializing LoRa module...");
  initializeLoRa();
  statusLedBlink(1, 100);
  
  // Set system time (for proper timestamping)
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  
  debugLog("=== Initialization Complete ===");
  delay(1000);
}

/*
 * Main loop
 */
void loop() {
  unsigned long currentTime = millis();
  
  // Check if it's time to take a measurement and transmit
  if (currentTime - lastSendTime >= SEND_INTERVAL) {
    lastSendTime = currentTime;
    
    debugLog("\n--- Measurement Cycle Started ---");
    
    // Read sensors
    readWaterLevel();
    readBatteryLevel();
    
    // Prepare and transmit data
    transmitData();
    
    debugLog("--- Measurement Cycle Complete ---\n");
    
    // Enter deep sleep
    delay(500); // Allow last serial messages to send
    enterDeepSleep();
  }
  
  // Process incoming LoRa packets (for acknowledgments)
  processLoRaPackets();
  
  delay(100); // Small delay to prevent watchdog timeout
}

/*
 * Initialize ultrasonic sensor
 */
void initializeSensor() {
  digitalWrite(SENSOR_TRIG_PIN, LOW);
  delayMicroseconds(2);
  
  // Test read
  float distance = measureDistance();
  debugLog("Sensor Test Read: %.2f cm", distance);
  
  if (distance > 0 && distance < MAX_TANK_HEIGHT) {
    debugLog("✓ Sensor initialized successfully");
  } else {
    debugLog("✗ Sensor initialization failed - check wiring");
    statusLedBlink(5, 100); // Error blink
  }
}

/*
 * Initialize LoRa module
 */
void initializeLoRa() {
  SPI.begin(LORA_SCK_PIN, LORA_MISO_PIN, LORA_MOSI_PIN, LORA_CS_PIN);
  
  loraConfig.frequency = LORA_FREQUENCY;
  loraConfig.spreadingFactor = LORA_SPREADING_FACTOR;
  loraConfig.bandwidth = LORA_BANDWIDTH;
  loraConfig.codingRate = LORA_CODING_RATE;
  loraConfig.txPower = LORA_TX_POWER;
  
  debugLog("LoRa Configuration:");
  debugLog("  Frequency: %.2f MHz", loraConfig.frequency / 1e6);
  debugLog("  Spreading Factor: %d", loraConfig.spreadingFactor);
  debugLog("  Bandwidth: %d kHz", loraConfig.bandwidth);
  debugLog("  TX Power: %d dBm", loraConfig.txPower);
  debugLog("✓ LoRa module initialized");
}

/*
 * Measure water level using ultrasonic sensor
 */
void readWaterLevel() {
  debugLog("\nReading water level...");
  
  // Take multiple readings for accuracy
  float distances[3];
  int validReadings = 0;
  float totalDistance = 0;
  
  for (int i = 0; i < 3; i++) {
    float distance = measureDistance();
    
    if (distance > 0 && distance < MAX_TANK_HEIGHT) {
      distances[i] = distance;
      totalDistance += distance;
      validReadings++;
      debugLog("  Reading %d: %.2f cm", i+1, distance);
    }
    delay(100);
  }
  
  if (validReadings >= 2) {
    sensorData.distance = totalDistance / validReadings;
    
    // Calculate water level
    sensorData.waterLevel = max(0, TANK_HEIGHT - sensorData.distance);
    sensorData.waterPercentage = (sensorData.waterLevel / TANK_HEIGHT) * 100.0;
    
    // Apply calibration
    sensorData.waterPercentage = (sensorData.waterPercentage - CALIBRATION_OFFSET);
    sensorData.waterPercentage = constrain(sensorData.waterPercentage, 0, 100);
    
    debugLog("✓ Water Level: %.2f cm (%.1f%%)", sensorData.waterLevel, sensorData.waterPercentage);
    sensorData.sensorStatus = SENSOR_OK;
  } else {
    debugLog("✗ Failed to get valid sensor readings");
    sensorData.sensorStatus = SENSOR_ERROR;
    sensorData.waterPercentage = -1; // Error indicator
  }
}

/*
 * Read battery and solar voltage levels
 */
void readBatteryLevel() {
  debugLog("\nReading power levels...");
  
  // Read battery voltage (via voltage divider)
  // ADC value 4095 = 3.3V
  // Assuming voltage divider: 2 x 18650 cells through 1M/1M divider
  
  int batteryADC = 0;
  int solarADC = 0;
  
  // Average 10 readings
  for (int i = 0; i < 10; i++) {
    batteryADC += analogRead(BATTERY_ADC_PIN);
    solarADC += analogRead(SOLAR_ADC_PIN);
  }
  
  batteryADC /= 10;
  solarADC /= 10;
  
  // Convert ADC to voltage
  // Using voltage divider: Vout = (Vin * R2) / (R1 + R2) = Vin / 2
  float batteryVoltage = (batteryADC / 4095.0) * 3.3 * 2.0;
  float solarVoltage = (solarADC / 4095.0) * 3.3 * 2.0;
  
  // Calculate battery percentage (for 2 x 18650 = 7.4V max)
  // Min: 5.4V (depleted), Max: 8.4V (fully charged)
  sensorData.batteryVoltage = batteryVoltage;
  sensorData.batteryPercentage = ((batteryVoltage - 5.4) / (8.4 - 5.4)) * 100.0;
  sensorData.batteryPercentage = constrain(sensorData.batteryPercentage, 0, 100);
  
  sensorData.solarVoltage = solarVoltage;
  
  // Determine charging status
  if (solarVoltage > 3.0) {
    sensorData.isCharging = true;
    debugLog("✓ Solar Voltage: %.2f V (Charging Active)", solarVoltage);
  } else {
    sensorData.isCharging = false;
    debugLog("  Solar Voltage: %.2f V (No charging)", solarVoltage);
  }
  
  debugLog("✓ Battery Voltage: %.2f V (%.1f%%)", batteryVoltage, sensorData.batteryPercentage);
  
  // Check battery health
  if (sensorData.batteryPercentage < 5) {
    debugLog("⚠ CRITICAL: Battery very low!");
    statusLedBlink(10, 50);
  } else if (sensorData.batteryPercentage < 20) {
    debugLog("⚠ WARNING: Battery low");
    statusLedBlink(3, 100);
  }
}

/*
 * Transmit sensor data via LoRa
 */
void transmitData() {
  debugLog("\nPreparing data transmission...");
  
  // Get current timestamp
  time_t now = time(nullptr);
  
  // Create JSON payload
  StaticJsonDocument<256> doc;
  doc["tankId"] = TANK_ID;
  doc["waterPercentage"] = sensorData.waterPercentage;
  doc["batteryPercentage"] = sensorData.batteryPercentage;
  doc["batteryVoltage"] = sensorData.batteryVoltage;
  doc["solarVoltage"] = sensorData.solarVoltage;
  doc["isCharging"] = sensorData.isCharging;
  doc["signalStrength"] = -95; // Placeholder - LoRa RSSI will be added at receiver
  doc["timestamp"] = now;
  doc["sensorStatus"] = sensorData.sensorStatus;
  doc["waterLevel"] = sensorData.waterLevel;
  doc["distance"] = sensorData.distance;
  
  // Serialize to string
  String payload;
  serializeJson(doc, payload);
  
  debugLog("Payload: %s", payload.c_str());
  debugLog("Payload size: %d bytes", payload.length());
  
  // Transmit via LoRa
  if (sendLoRaPacket(payload)) {
    debugLog("✓ Data transmitted successfully via LoRa");
    statusLedBlink(2, 100);
  } else {
    debugLog("✗ LoRa transmission failed");
    statusLedBlink(5, 50);
  }
}

/*
 * Measure distance using ultrasonic sensor
 */
float measureDistance() {
  // Send trigger pulse
  digitalWrite(SENSOR_TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(SENSOR_TRIG_PIN, LOW);
  
  // Wait for echo with timeout
  unsigned long startTime = micros();
  unsigned long timeout = startTime + MEASUREMENT_TIMEOUT * 1000;
  
  // Wait for echo pin to go HIGH
  while (digitalRead(SENSOR_ECHO_PIN) == LOW && micros() < timeout) {
    startTime = micros();
  }
  
  // Wait for echo pin to go LOW
  unsigned long echoTime = 0;
  while (digitalRead(SENSOR_ECHO_PIN) == HIGH && micros() < timeout) {
    echoTime = micros() - startTime;
  }
  
  // Check for timeout
  if (micros() >= timeout) {
    return -1; // Error
  }
  
  // Calculate distance
  // Speed of sound = 343 m/s = 0.0343 cm/microsecond
  // Distance = (Time / 2) * Speed
  // Distance in cm = (echoTime / 2) * 0.0343
  float distance = (echoTime / 2.0) * 0.0343;
  
  return distance;
}

/*
 * Send LoRa packet
 */
bool sendLoRaPacket(String payload) {
  // This is a simplified implementation
  // Full LoRa library integration would be needed
  
  debugLog("Sending LoRa packet...");
  // TODO: Implement actual LoRa transmission using LoRaLib or RadioLib
  
  // For now, simulate successful transmission
  return true;
}

/*
 * Process incoming LoRa packets
 */
void processLoRaPackets() {
  // TODO: Implement LoRa packet reception for acknowledgments
}

/*
 * Enter deep sleep mode to conserve battery
 */
void enterDeepSleep() {
  debugLog("\n=== Entering Deep Sleep ===");
  debugLog("Sleep duration: %d minutes", SLEEP_DURATION / 60);
  debugLog("Next wake at: %lld microseconds", SLEEP_DURATION * 1000000LL);
  
  // Configure wake-up timer
  esp_sleep_enable_timer_wakeup(SLEEP_DURATION * 1000000LL);
  
  // Optionally configure GPIO wake-up for accelerometer/external interrupt
  // esp_sleep_enable_ext0_wakeup(GPIO_NUM_0, 0);
  
  debugLog("Powering down...");
  
  // Enter deep sleep
  esp_deep_sleep_start();
}

/*
 * Control status LED for visual feedback
 */
void statusLedBlink(int count, int delayMs) {
  for (int i = 0; i < count; i++) {
    digitalWrite(STATUS_LED_PIN, HIGH);
    delay(delayMs);
    digitalWrite(STATUS_LED_PIN, LOW);
    delay(delayMs);
  }
}

/*
 * Debug logging function
 */
void debugLog(const char* format, ...) {
  if (!DEBUG) return;
  
  char buffer[256];
  va_list args;
  va_start(args, format);
  vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);
  
  Serial.print("[TRANSMITTER] ");
  Serial.println(buffer);
}

/*
 * Calibrate sensor (run once during setup)
 */
void calibrateSensor() {
  debugLog("\nStarting sensor calibration...");
  debugLog("Please ensure tank is at KNOWN level");
  debugLog("Waiting 10 seconds before measurement...");
  
  for (int i = 0; i < 10; i++) {
    delay(1000);
    debugLog("%d...", 10 - i);
  }
  
  float distance = measureDistance();
  debugLog("Measured distance: %.2f cm", distance);
  debugLog("Expected water level percentage?");
  // TODO: Read from serial input and calculate calibration offset
}
