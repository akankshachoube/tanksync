/*
 * TankSync - Smart Water Tank Monitoring System
 * Receiver Unit Firmware
 * 
 * Features:
 * - Receive LoRa packets from transmitter units
 * - Display data on SSD1306 OLED display
 * - WiFi connectivity for cloud upload
 * - Firebase integration
 * - Multi-tank support
 * - Alert generation and forwarding
 * 
 * Hardware:
 * - ESP32 DevKit V1
 * - SX1278 LoRa Module
 * - SSD1306 OLED Display (128x64)
 * - WiFi built-in
 * - 12V Power Adapter
 * 
 * Author: Akanksha Choube
 * Version: 1.0.0
 * Date: June 2026
 */

#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include "config.h"
#include "display.h"
#include "lora.h"
#include "firebase_handler.h"

// Debug flag
#define DEBUG 1

// Pin definitions
#define LORA_CS_PIN 4
#define LORA_RST_PIN 14
#define LORA_DIO0_PIN 26
#define LORA_MOSI_PIN 23
#define LORA_MISO_PIN 19
#define LORA_SCK_PIN 18

#define OLED_SDA_PIN 21
#define OLED_SCL_PIN 22

#define STATUS_LED_PIN 2

// Global variables
DisplayHandler display;
LoRaHandler lora;
FirebaseHandler firebase;

struct ReceivedTankData {
  String tankId;
  float waterPercentage;
  float batteryPercentage;
  float signalStrength;
  unsigned long timestamp;
  bool isValid;
};

ReceivedTankData tankDataArray[4]; // Support up to 4 tanks
uint8_t activeTankIndex = 0;

unsigned long lastDisplayUpdate = 0;
unsigned long lastCloudSync = 0;
unsigned long lastWiFiCheck = 0;

const unsigned long DISPLAY_UPDATE_INTERVAL = 5000;   // 5 seconds
const unsigned long CLOUD_SYNC_INTERVAL = 60000;      // 1 minute
const unsigned long WIFI_CHECK_INTERVAL = 30000;      // 30 seconds

// Function prototypes
void initializeDisplay();
void initializeLoRa();
void initializeWiFi();
void initializeFirebase();
void handleLoRaPacket(const char* payload);
void updateDisplay();
void syncToCloud();
void checkWiFiConnection();
void statusLedBlink(int count, int delayMs);
void debugLog(const char* format, ...);

/*
 * Setup function
 */
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  debugLog("\n\n=== TankSync Receiver Unit Initializing ===");
  debugLog("Firmware Version: 1.0.0");
  debugLog("Build Date: June 2026");
  
  // Initialize pins
  pinMode(STATUS_LED_PIN, OUTPUT);
  
  // Startup LED sequence
  statusLedBlink(3, 200);
  
  // Initialize display
  debugLog("Initializing OLED display...");
  initializeDisplay();
  display.showSplashScreen();
  statusLedBlink(1, 100);
  
  // Initialize LoRa
  debugLog("Initializing LoRa module...");
  initializeLoRa();
  statusLedBlink(1, 100);
  
  // Initialize WiFi
  debugLog("Initializing WiFi...");
  initializeWiFi();
  statusLedBlink(1, 100);
  
  // Initialize Firebase
  if (WiFi.status() == WL_CONNECTED) {
    debugLog("Initializing Firebase...");
    initializeFirebase();
    statusLedBlink(1, 100);
  }
  
  // Initialize tank data array
  for (int i = 0; i < 4; i++) {
    tankDataArray[i].tankId = "TANK_" + String(i + 1);
    tankDataArray[i].isValid = false;
  }
  
  // Set system time
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  
  debugLog("=== Initialization Complete ===");
  
  display.showMainScreen();
}

/*
 * Main loop
 */
void loop() {
  unsigned long currentTime = millis();
  
  // Check LoRa for incoming packets
  if (lora.hasData()) {
    String payload = lora.readPacket();
    handleLoRaPacket(payload.c_str());
  }
  
  // Update display periodically
  if (currentTime - lastDisplayUpdate >= DISPLAY_UPDATE_INTERVAL) {
    lastDisplayUpdate = currentTime;
    updateDisplay();
  }
  
  // Sync to cloud periodically
  if (currentTime - lastCloudSync >= CLOUD_SYNC_INTERVAL) {
    lastCloudSync = currentTime;
    syncToCloud();
  }
  
  // Check WiFi connection
  if (currentTime - lastWiFiCheck >= WIFI_CHECK_INTERVAL) {
    lastWiFiCheck = currentTime;
    checkWiFiConnection();
  }
  
  delay(100);
}

/*
 * Initialize OLED display
 */
void initializeDisplay() {
  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
  display.init();
  debugLog("✓ Display initialized");
}

/*
 * Initialize LoRa module
 */
void initializeLoRa() {
  SPI.begin(LORA_SCK_PIN, LORA_MISO_PIN, LORA_MOSI_PIN, LORA_CS_PIN);
  
  lora.init(LORA_CS_PIN, LORA_RST_PIN, LORA_DIO0_PIN);
  lora.setFrequency(LORA_FREQUENCY);
  lora.setSpreadingFactor(LORA_SPREADING_FACTOR);
  lora.setBandwidth(LORA_BANDWIDTH);
  lora.setTxPower(LORA_TX_POWER);
  
  debugLog("✓ LoRa module initialized");
  debugLog("  Frequency: %.2f MHz", LORA_FREQUENCY / 1e6);
  debugLog("  SF: %d, BW: %d kHz", LORA_SPREADING_FACTOR, LORA_BANDWIDTH / 1000);
}

/*
 * Initialize WiFi
 */
void initializeWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    debugLog("✓ WiFi connected");
    debugLog("  IP: %s", WiFi.localIP().toString().c_str());
    debugLog("  Signal: %d dBm", WiFi.RSSI());
  } else {
    debugLog("✗ WiFi connection failed");
  }
}

/*
 * Initialize Firebase
 */
void initializeFirebase() {
  firebase.init(FIREBASE_HOST, FIREBASE_AUTH);
  debugLog("✓ Firebase initialized");
}

/*
 * Handle received LoRa packet
 */
void handleLoRaPacket(const char* payload) {
  debugLog("\n=== LoRa Packet Received ===");
  debugLog("Payload: %s", payload);
  
  // Parse JSON payload
  StaticJsonDocument<256> doc;
  DeserializationError error = deserializeJson(doc, payload);
  
  if (error) {
    debugLog("✗ JSON parse error: %s", error.c_str());
    return;
  }
  
  // Extract data
  String tankId = doc["tankId"];
  float waterPercentage = doc["waterPercentage"];
  float batteryPercentage = doc["batteryPercentage"];
  unsigned long timestamp = doc["timestamp"];
  
  debugLog("Tank: %s", tankId.c_str());
  debugLog("Water: %.1f%%, Battery: %.1f%%", waterPercentage, batteryPercentage);
  
  // Get current RSSI from LoRa module
  int8_t rssi = lora.getRSSI();
  
  // Find tank in array and update
  for (int i = 0; i < 4; i++) {
    if (tankDataArray[i].tankId == tankId) {
      tankDataArray[i].waterPercentage = waterPercentage;
      tankDataArray[i].batteryPercentage = batteryPercentage;
      tankDataArray[i].signalStrength = rssi;
      tankDataArray[i].timestamp = timestamp;
      tankDataArray[i].isValid = true;
      activeTankIndex = i;
      
      debugLog("✓ Tank data updated (Tank %d)", i + 1);
      break;
    }
  }
  
  // Check for alerts
  checkAndGenerateAlerts(tankId, waterPercentage, batteryPercentage);
  
  // LED feedback
  statusLedBlink(2, 100);
}

/*
 * Update display with latest tank data
 */
void updateDisplay() {
  if (!tankDataArray[activeTankIndex].isValid) {
    display.showNoData();
    return;
  }
  
  ReceivedTankData& data = tankDataArray[activeTankIndex];
  
  // Prepare display data
  DisplayData displayData;
  displayData.tankName = "Tank " + String(activeTankIndex + 1);
  displayData.waterLevel = (int)data.waterPercentage;
  displayData.batteryLevel = (int)data.batteryPercentage;
  displayData.signalStrength = (int)((data.signalStrength + 120) * 100 / 60); // Convert RSSI to %
  displayData.status = "Active";
  
  // Calculate age of data
  unsigned long dataAge = millis() / 1000 - data.timestamp;
  if (dataAge < 60) {
    displayData.lastUpdate = "< 1 min";
  } else if (dataAge < 3600) {
    displayData.lastUpdate = String(dataAge / 60) + " min";
  } else {
    displayData.lastUpdate = "Offline";
  }
  
  display.updateMainScreen(displayData);
}

/*
 * Sync data to Firebase
 */
void syncToCloud() {
  if (WiFi.status() != WL_CONNECTED) {
    debugLog("⚠ WiFi not connected, skipping cloud sync");
    return;
  }
  
  debugLog("\n=== Cloud Sync Started ===");
  
  // Sync each valid tank
  for (int i = 0; i < 4; i++) {
    if (!tankDataArray[i].isValid) continue;
    
    ReceivedTankData& data = tankDataArray[i];
    
    // Create data structure
    StaticJsonDocument<256> doc;
    doc["waterPercentage"] = data.waterPercentage;
    doc["batteryPercentage"] = data.batteryPercentage;
    doc["signalStrength"] = data.signalStrength;
    doc["timestamp"] = data.timestamp;
    
    // Upload to Firebase
    String path = "/tanks/" + data.tankId;
    if (firebase.writeData(path, doc)) {
      debugLog("✓ %s synced to cloud", data.tankId.c_str());
    } else {
      debugLog("✗ %s sync failed", data.tankId.c_str());
    }
  }
  
  debugLog("=== Cloud Sync Complete ===");
}

/*
 * Check WiFi connection and reconnect if needed
 */
void checkWiFiConnection() {
  if (WiFi.status() == WL_CONNECTED) {
    debugLog("✓ WiFi: Connected (RSSI: %d dBm)", WiFi.RSSI());
  } else {
    debugLog("⚠ WiFi: Disconnected - Attempting reconnect");
    WiFi.reconnect();
  }
}

/*
 * Check for alert conditions
 */
void checkAndGenerateAlerts(String tankId, float waterLevel, float batteryLevel) {
  // Water level alerts
  if (waterLevel < 20) {
    firebase.sendAlert(tankId, "LOW_WATER", "Water level below 20%");
    debugLog("⚠ ALERT: Low water - %s", tankId.c_str());
  }
  
  if (waterLevel > 95) {
    firebase.sendAlert(tankId, "HIGH_WATER", "Water level above 95%");
    debugLog("⚠ ALERT: High water - %s", tankId.c_str());
  }
  
  // Battery alerts
  if (batteryLevel < 20) {
    firebase.sendAlert(tankId, "LOW_BATTERY", "Battery below 20%");
    debugLog("⚠ ALERT: Low battery - %s", tankId.c_str());
  }
  
  if (batteryLevel < 5) {
    firebase.sendAlert(tankId, "CRITICAL_BATTERY", "Battery critical!");
    debugLog("⚠ ALERT: Critical battery - %s", tankId.c_str());
  }
}

/*
 * Control status LED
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
 * Debug logging
 */
void debugLog(const char* format, ...) {
  if (!DEBUG) return;
  
  char buffer[256];
  va_list args;
  va_start(args, format);
  vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);
  
  Serial.print("[RECEIVER] ");
  Serial.println(buffer);
}
