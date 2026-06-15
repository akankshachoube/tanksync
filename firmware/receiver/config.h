/*
 * TankSync Receiver Configuration Header
 */

#ifndef TANKSYNC_RECEIVER_CONFIG_H
#define TANKSYNC_RECEIVER_CONFIG_H

// ============================================
// LORA COMMUNICATION
// ============================================

#define LORA_FREQUENCY 915000000.0 // 915 MHz (US)
#define LORA_SPREADING_FACTOR 7
#define LORA_BANDWIDTH 125000 // 125 kHz
#define LORA_CODING_RATE 5
#define LORA_TX_POWER 17 // dBm

// ============================================
// WIFI CONFIGURATION
// ============================================

#define WIFI_SSID "YOUR_SSID"
#define WIFI_PASSWORD "YOUR_PASSWORD"
#define WIFI_TIMEOUT 20000 // 20 seconds

// ============================================
// FIREBASE CONFIGURATION
// ============================================

#define FIREBASE_HOST "your-project.firebaseio.com"
#define FIREBASE_AUTH "your_firebase_auth_token"

// ============================================
// DISPLAY CONFIGURATION
// ============================================

#define DISPLAY_WIDTH 128
#define DISPLAY_HEIGHT 64
#define DISPLAY_REFRESH_RATE 5000 // 5 seconds

// ============================================
// SYNC INTERVALS
// ============================================

#define CLOUD_SYNC_INTERVAL 60000   // 1 minute
#define DATA_RETENTION_TIME 86400   // 24 hours (seconds)
#define DEVICE_OFFLINE_THRESHOLD 1800 // 30 minutes

// ============================================
// DEBUG
// ============================================

#define DEBUG_MODE 1
#define DEBUG_BAUD 115200

#endif // TANKSYNC_RECEIVER_CONFIG_H
