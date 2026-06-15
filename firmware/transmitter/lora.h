/*
 * TankSync LoRa Communication Module
 */

#ifndef TANKSYNC_LORA_H
#define TANKSYNC_LORA_H

#include <Arduino.h>
#include <SPI.h>

// LoRa configuration structure
struct LoRaConfig {
  float frequency;          // Hz
  uint8_t spreadingFactor;  // 7-12
  uint32_t bandwidth;       // Hz (125000, 250000, 500000)
  uint8_t codingRate;       // 5-8
  int8_t txPower;           // dBm
  bool enableCRC;           // Enable CRC checking
  bool enableLowDataRateOpt; // For high spreading factors
};

// LoRa packet structure
struct LoRaPacket {
  uint8_t destinationAddress;
  uint8_t sourceAddress;
  uint8_t packetId;
  uint16_t payloadLength;
  uint8_t payload[256];
  int8_t rssi;
  float snr;
  unsigned long receivedTime;
};

// LoRa communication utility class
class LoRaCommunication {
public:
  static const uint32_t FREQUENCY_915MHZ = 915000000;
  static const uint32_t FREQUENCY_868MHZ = 868000000;
  static const uint32_t FREQUENCY_433MHZ = 433000000;
  
  // Spreading factor constants
  static const uint8_t SF7 = 7;   // ~2 seconds air time
  static const uint8_t SF8 = 8;   // ~4 seconds air time
  static const uint8_t SF9 = 9;   // ~7 seconds air time
  static const uint8_t SF10 = 10; // ~15 seconds air time
  static const uint8_t SF11 = 11; // ~30 seconds air time
  static const uint8_t SF12 = 12; // ~60 seconds air time
  
  // Bandwidth constants (Hz)
  static const uint32_t BW_125KHZ = 125000;
  static const uint32_t BW_250KHZ = 250000;
  static const uint32_t BW_500KHZ = 500000;
  
  static String getFrequencyName(uint32_t freq) {
    if (freq == FREQUENCY_915MHZ) return "915 MHz (US)";
    if (freq == FREQUENCY_868MHZ) return "868 MHz (EU)";
    if (freq == FREQUENCY_433MHZ) return "433 MHz (ASIA)";
    return "Custom";
  }
  
  static String getSpreadingFactorName(uint8_t sf) {
    return "SF" + String(sf);
  }
  
  static uint32_t getBandwidthHz(uint32_t bw) {
    return bw;
  }
  
  // Calculate time on air (ToA) in milliseconds
  static uint32_t calculateTimeOnAir(uint8_t sf, uint32_t bandwidth, 
                                      uint16_t payloadLength) {
    // Simplified calculation
    // ToA increases significantly with higher SF
    float toaMs = 0;
    
    // Preamble time
    float preambleTime = (12.25 * (1 << sf)) / (bandwidth / 1000.0);
    
    // Payload time
    int32_t payloadTime = (((8 * payloadLength - 4 * sf + 28 + 16 - 20) / 
                            (4 * (sf - 2))) + 1) * (1 << sf) * 1000000;
    payloadTime = payloadTime / (bandwidth / 1000.0);
    
    toaMs = preambleTime + (payloadTime / 1000000.0);
    return (uint32_t)toaMs;
  }
  
  // Link budget calculation
  static int32_t calculateLinkBudget(int8_t txPower, float distance, 
                                      uint8_t sf, uint32_t bandwidth) {
    // Simplified path loss calculation (Friis equation)
    const float FREQUENCY = 915.0; // MHz
    float pathLoss = 20 * log10(distance) + 20 * log10(FREQUENCY) + 32.45;
    
    // Sensitivity calculation
    float sensitivity = -174 + 10 * log10(bandwidth) + 6 * sf;
    
    // Link budget = TX Power - Path Loss
    int32_t linkBudget = txPower - pathLoss;
    
    return linkBudget;
  }
};

// Global LoRa packet counter
static uint8_t loraPacketId = 0;

#endif // TANKSYNC_LORA_H
