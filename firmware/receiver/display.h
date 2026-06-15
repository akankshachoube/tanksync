/*
 * TankSync Display Handler (SSD1306 OLED)
 */

#ifndef TANKSYNC_DISPLAY_H
#define TANKSYNC_DISPLAY_H

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_GFX.h>

struct DisplayData {
  String tankName;
  int waterLevel;       // 0-100 %
  int batteryLevel;     // 0-100 %
  int signalStrength;   // 0-100 %
  String status;        // "Active", "Offline", etc.
  String lastUpdate;    // "2 min", "< 1 min", etc.
};

class DisplayHandler {
private:
  Adafruit_SSD1306 display;
  
public:
  DisplayHandler() : display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1) {}
  
  void init() {
    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
      Serial.println("SSD1306 allocation failed");
      while (1);
    }
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
  }
  
  void showSplashScreen() {
    display.clearDisplay();
    display.setTextSize(2);
    display.setCursor(20, 10);
    display.println("TANKSYNC");
    display.setTextSize(1);
    display.setCursor(30, 30);
    display.println("Water Tank");
    display.setCursor(25, 40);
    display.println("Monitoring System");
    display.setCursor(35, 55);
    display.println("v1.0.0");
    display.display();
  }
  
  void showMainScreen() {
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("=== TANKSYNC RECEIVER ===");
    display.println("Listening for LoRa packets...");
    display.println("Waiting for tank data...");
    display.display();
  }
  
  void showNoData() {
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("=== NO DATA ===");
    display.println("\nWaiting for transmitter...");
    display.println("Check LoRa connection");
    display.display();
  }
  
  void updateMainScreen(const DisplayData& data) {
    display.clearDisplay();
    display.setTextSize(1);
    
    // Header
    display.setCursor(0, 0);
    display.print(data.tankName);
    display.print(" - ");
    display.println(data.status);
    display.drawLine(0, 8, 128, 8, SSD1306_WHITE);
    
    // Water level
    display.setCursor(0, 12);
    display.print("Water: ");
    display.print(data.waterLevel);
    display.println("%");
    drawProgressBar(48, 12, 75, 8, data.waterLevel);
    
    // Battery
    display.setCursor(0, 24);
    display.print("Battery: ");
    display.print(data.batteryLevel);
    display.println("%");
    drawProgressBar(48, 24, 75, 8, data.batteryLevel);
    
    // Signal
    display.setCursor(0, 36);
    display.print("Signal: ");
    display.print(data.signalStrength);
    display.println("%");
    drawProgressBar(48, 36, 75, 8, data.signalStrength);
    
    // Status line
    display.drawLine(0, 48, 128, 48, SSD1306_WHITE);
    display.setCursor(0, 52);
    display.print("Last Update: ");
    display.println(data.lastUpdate);
    
    display.display();
  }
  
private:
  void drawProgressBar(int x, int y, int width, int height, int percentage) {
    // Draw outline
    display.drawRect(x, y, width, height, SSD1306_WHITE);
    
    // Draw filled portion
    int filledWidth = (width - 2) * percentage / 100;
    display.fillRect(x + 1, y + 1, filledWidth, height - 2, SSD1306_WHITE);
  }
};

#endif // TANKSYNC_DISPLAY_H
