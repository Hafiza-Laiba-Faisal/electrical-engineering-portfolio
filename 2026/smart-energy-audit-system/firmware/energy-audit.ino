/*
 * ============================================================
 * ENERGYPRO SMART METER - MODIFIED FOR 2.4" ILI9341 TFT LCD
 * ============================================================
 * Hardware: ESP32 + PZEM-004T + 2.4" ILI9341 TFT (8-bit Parallel)
 * 
 * Library: TFT_eSPI by Bodmer (replaces Adafruit_ST7735)
 * 
 * IMPORTANT: User_Setup.h in TFT_eSPI library must have:
 * #define ILI9341_DRIVER
 * #define ESP32_PARALLEL
 * TFT_CS=33, TFT_DC=15, TFT_RST=5, TFT_WR=22, TFT_RD=23
 * TFT_D0=13, TFT_D1=14, TFT_D2=26, TFT_D3=25
 * TFT_D4=18, TFT_D5=19, TFT_D6=27, TFT_D7=21
 * ============================================================
 */

#include <PZEM004Tv30.h>
#include <TFT_eSPI.h> // TFT_eSPI (handles GFX + display driver)
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <EEPROM.h>

// ======================== PIN DEFINITIONS ========================
// TFT pins are defined in TFT_eSPI User_Setup.h — NOT here!
// PZEM-004T Serial2 pins
#define PZEM_RX_PIN 16
#define PZEM_TX_PIN 17
// Relay and Button
#define RELAY_PIN 4
#define BUTTON_PIN 32

// ======================== WiFi & AUTH ========================
const char* ssid = "radeon-ThinkPad-E495";
const char* password = "PucaWyxp";
// const char* ssid = "Mahnoor Riaz";
// const char* password = "0123456798";
const char* admin_username = "admin";
const char* admin_password = "admin123";

// ======================== EEPROM ========================
#define EEPROM_SIZE 128
#define BALANCE_ADDR 0
#define ENERGY_ADDR 4
#define OVER_VOLTAGE_THRESHOLD_ADDR 8
#define OVER_CURRENT_THRESHOLD_ADDR 12
#define THEFT_CURRENT_THRESHOLD_ADDR 16
#define MINIMUM_BALANCE_ADDR 20
#define COST_PER_KWH_ADDR 24

// ======================== DEFAULTS ========================
#define DEFAULT_OVER_VOLTAGE_THRESHOLD 260.0
#define DEFAULT_OVER_CURRENT_THRESHOLD 10.0
#define DEFAULT_THEFT_CURRENT_THRESHOLD 0.02
#define DEFAULT_MINIMUM_BALANCE 0.0
#define DEFAULT_COST_PER_KWH 8.5
#define DEFAULT_BALANCE 0.0
#define DEFAULT_ENERGY 0.0

// ======================== CUSTOM COLORS (RGB565) ========================
#define C_BLACK TFT_BLACK
#define C_WHITE TFT_WHITE
#define C_RED TFT_RED
#define C_GREEN TFT_GREEN
#define C_BLUE TFT_BLUE
#define C_CYAN TFT_CYAN
#define C_YELLOW TFT_YELLOW
#define C_ORANGE TFT_ORANGE
#define C_MAGENTA TFT_MAGENTA
#define C_DARKGRAY TFT_DARKGREY
#define C_NAVY 0x1A36 // Dark navy for header
#define C_DARKBG 0x2945 // Dark box background

// ======================== LAYOUT for 320x240 (2.4" Landscape) ========================
// These replace the old 160x128 constants
const int SCREEN_W = 320;
const int SCREEN_H = 240;
const int HEADER_HEIGHT = 28;
const int BOX_HEIGHT = 48;
const int BOX_ROUND_RADIUS = 6;
const int BOX_MARGIN = 4;
const int COL_GAP = 6;
const int BOX_WIDTH = (SCREEN_W - 2 * BOX_MARGIN - COL_GAP) / 2; // ~153px
const int BOX_VERTICAL_START = HEADER_HEIGHT + 6; // y=34
const int ROW_SPACING = BOX_HEIGHT + 6; // 54px per row
const int LABEL_Y_OFFSET = 6;
const int VALUE_Y_OFFSET = 24;
const int FOOTER_Y = BOX_VERTICAL_START + (ROW_SPACING * 3) + 4; // y=200
const int FOOTER_HEIGHT = SCREEN_H - FOOTER_Y - 2; // ~38px
const int FOOTER_TEXT_OFFSET = 10;

// ======================== OBJECTS ========================
TFT_eSPI tft = TFT_eSPI(); // Pin config from User_Setup.h
PZEM004Tv30 pzem(Serial2, PZEM_RX_PIN, PZEM_TX_PIN);
WebServer server(80);

// ======================== GLOBAL VARIABLES ========================
// Timing
unsigned long measurementInterval = 2000;
unsigned long lastReadTime = 0;
unsigned long screenRefreshTime = 0;
unsigned long balanceUpdateTime = 0;
const unsigned long SCREEN_REFRESH = 1000;
const unsigned long BALANCE_INTERVAL = 60000;

// Display
bool layoutDrawn = false;
int displayPage = 0; // 0=main, 1=alerts
unsigned long pageChangeTime = 0;

// Notifications
unsigned long notificationEndTime = 0;
String currentNotification = "";
uint16_t notificationColor = C_WHITE;
const unsigned long NOTIF_INTERVAL = 300000; // 5 min periodic notifications
unsigned long lastNotificationTime = 0;

// System State
bool pzemConnected = true;
bool relayState = true;
float balance = 0.0;
float lastEnergy = 0.0;
bool faultDetected = false;
bool theftDetected = false;
bool manualOverride = false;

// Configurable Thresholds (loaded from EEPROM)
float overVoltageThreshold = DEFAULT_OVER_VOLTAGE_THRESHOLD;
float overCurrentThreshold = DEFAULT_OVER_CURRENT_THRESHOLD;
float theftCurrentThreshold = DEFAULT_THEFT_CURRENT_THRESHOLD;
float minimumBalance = DEFAULT_MINIMUM_BALANCE;
float costPerKWh = DEFAULT_COST_PER_KWH;

// WiFi
String ipAddressStr = "";
unsigned long lastWifiCheckTime = 0;
const unsigned long WIFI_RECHECK = 30000;

// Button debounce
const unsigned long debounceDelay = 50;
unsigned long lastButtonPress = 0;
bool buttonState = false;
bool lastButtonState = false;
unsigned long buttonPressStartTime = 0;
bool manualRelayControlActive = false;

// PZEM readings
struct PzemData {
 float voltage;
 float current;
 float power;
 float energy;
 bool isValid;
};
PzemData readings = {0, 0, 0, 0, false};

// Text buffers to track changes
char lastVoltageText[20] = "";
char lastCurrentText[20] = "";
char lastPowerText[20] = "";
char lastEnergyText[20] = "";
char lastBalanceText[20] = "";
char lastStatusText[20] = "";

// ======================== WEB PAGES ========================
#include "web_pages.h"

// ======================== HELPER FUNCTIONS ========================

// Set text color and size on TFT
void setTextStyle(uint16_t color, uint8_t size = 1) {
 tft.setTextColor(color, C_BLACK); // With background for clean overwrite
 tft.setTextSize(size);
}

// Set text color only (transparent background)
void setTextColor(uint16_t color) {
 tft.setTextColor(color);
}

// Clear a rectangular area
void clearArea(int x, int y, int w, int h) {
 tft.fillRect(x, y, w, h, C_BLACK);
}

// Debug print
void debugPrint(const char* action, bool success) {
 Serial.print("[");
 Serial.print(action);
 Serial.print("] ");
 Serial.println(success ? "OK" : "FAIL");
}

// ======================== EEPROM FUNCTIONS ========================

void saveBalance() {
 EEPROM.writeFloat(BALANCE_ADDR, balance);
 EEPROM.writeFloat(ENERGY_ADDR, lastEnergy);
 EEPROM.commit();
 debugPrint("SaveBalance", true);
}

void loadBalance() {
 balance = EEPROM.readFloat(BALANCE_ADDR);
 lastEnergy = EEPROM.readFloat(ENERGY_ADDR);
 if (isnan(balance) || balance < 0) balance = 0.0;
 if (isnan(lastEnergy) || lastEnergy < 0) lastEnergy = 0.0;
 debugPrint("LoadBalance", true);
}

void saveThresholds() {
 EEPROM.writeFloat(OVER_VOLTAGE_THRESHOLD_ADDR, overVoltageThreshold);
 EEPROM.writeFloat(OVER_CURRENT_THRESHOLD_ADDR, overCurrentThreshold);
 EEPROM.writeFloat(THEFT_CURRENT_THRESHOLD_ADDR, theftCurrentThreshold);
 EEPROM.writeFloat(MINIMUM_BALANCE_ADDR, minimumBalance);
 EEPROM.writeFloat(COST_PER_KWH_ADDR, costPerKWh);
 EEPROM.commit();
 debugPrint("SaveThresholds", true);
}

void loadThresholds() {
 overVoltageThreshold = EEPROM.readFloat(OVER_VOLTAGE_THRESHOLD_ADDR);
 overCurrentThreshold = EEPROM.readFloat(OVER_CURRENT_THRESHOLD_ADDR);
 theftCurrentThreshold = EEPROM.readFloat(THEFT_CURRENT_THRESHOLD_ADDR);
 minimumBalance = EEPROM.readFloat(MINIMUM_BALANCE_ADDR);
 costPerKWh = EEPROM.readFloat(COST_PER_KWH_ADDR);

 if (isnan(overVoltageThreshold) || overVoltageThreshold <= 0)
 overVoltageThreshold = DEFAULT_OVER_VOLTAGE_THRESHOLD;
 if (isnan(overCurrentThreshold) || overCurrentThreshold <= 0)
 overCurrentThreshold = DEFAULT_OVER_CURRENT_THRESHOLD;
 if (isnan(theftCurrentThreshold) || theftCurrentThreshold < 0)
 theftCurrentThreshold = DEFAULT_THEFT_CURRENT_THRESHOLD;
 if (isnan(minimumBalance))
 minimumBalance = DEFAULT_MINIMUM_BALANCE;
 if (isnan(costPerKWh) || costPerKWh <= 0)
 costPerKWh = DEFAULT_COST_PER_KWH;

 debugPrint("LoadThresholds", true);
}

void resetEEPROMToDefaults() {
 balance = DEFAULT_BALANCE;
 lastEnergy = DEFAULT_ENERGY;
 overVoltageThreshold = DEFAULT_OVER_VOLTAGE_THRESHOLD;
 overCurrentThreshold = DEFAULT_OVER_CURRENT_THRESHOLD;
 theftCurrentThreshold = DEFAULT_THEFT_CURRENT_THRESHOLD;
 minimumBalance = DEFAULT_MINIMUM_BALANCE;
 costPerKWh = DEFAULT_COST_PER_KWH;
 saveBalance();
 saveThresholds();
 debugPrint("FactoryReset", true);
}

// ======================== NOTIFICATION SYSTEM ========================

void showNotification(const String& message, uint16_t color, unsigned long duration = 5000) {
 currentNotification = message;
 notificationColor = color;
 notificationEndTime = millis() + duration;

 // Draw immediately on footer area
 tft.fillRect(BOX_MARGIN, FOOTER_Y, SCREEN_W - 2 * BOX_MARGIN, FOOTER_HEIGHT, C_BLACK);
 tft.setTextSize(1);
 setTextColor(color);
 tft.setCursor(BOX_MARGIN + 4, FOOTER_Y + FOOTER_TEXT_OFFSET);
 tft.print(message);
}

void clearNotification() {
 tft.fillRect(BOX_MARGIN, FOOTER_Y, SCREEN_W - 2 * BOX_MARGIN, FOOTER_HEIGHT, C_BLACK);
 notificationEndTime = 0;
 // Redraw IP address
 tft.setTextSize(1);
 setTextColor(C_GREEN);
 tft.setCursor(BOX_MARGIN + 4, FOOTER_Y + FOOTER_TEXT_OFFSET);
 tft.print("IP: ");
 if (WiFi.status() == WL_CONNECTED) {
 tft.print(ipAddressStr);
 } else {
 setTextColor(C_RED);
 tft.print("Not Connected");
 }
}

// ======================== PZEM READING ========================

void readPzemData() {
 readings.voltage = pzem.voltage();
 readings.current = pzem.current();
 readings.power = pzem.power();
 readings.energy = pzem.energy();
 readings.isValid = !(isnan(readings.voltage) || readings.voltage < 1.0);

 bool newStatus = readings.isValid;
 if (pzemConnected != newStatus) {
 pzemConnected = newStatus;
 showNotification(pzemConnected ? "PZEM Connected" : "PZEM Disconnected!",
 pzemConnected ? C_GREEN : C_RED);
 }
 debugPrint("PZEM", readings.isValid);
}

// ======================== BALANCE UPDATE ========================

void updateBalance() {
 if (!readings.isValid) return;

 float energyUsed = readings.energy - lastEnergy;
 if (energyUsed < 0) energyUsed = readings.energy; // Counter was reset

 float cost = energyUsed * costPerKWh;
 if (relayState && !manualOverride && cost > 0) {
 balance -= cost;
 if (balance < 0) balance = 0;
 debugPrint("BalanceDeduct", true);
 }
 lastEnergy = readings.energy;
}

// ======================== FAULT & THEFT CHECK ========================

void checkFaultsAndTheft() {
 if (!readings.isValid) return;

 // Over-voltage or over-current
 bool newFault = (readings.voltage > overVoltageThreshold ||
 readings.current > overCurrentThreshold);
 if (newFault != faultDetected) {
 faultDetected = newFault;
 showNotification(faultDetected ? "FAULT DETECTED!" : "Fault Cleared",
 faultDetected ? C_RED : C_GREEN);
 }

 // Theft: current flowing while relay is off
 bool newTheft = (!relayState && readings.current > theftCurrentThreshold);
 if (newTheft != theftDetected) {
 theftDetected = newTheft;
 showNotification(theftDetected ? "THEFT DETECTED!" : "Theft Alert Cleared",
 theftDetected ? C_RED : C_GREEN);
 }
}

// ======================== RELAY CONTROL ========================

void controlRelay() {
 if (manualOverride) return;

 bool shouldBeOn = (balance > minimumBalance && !faultDetected);
 if (relayState != shouldBeOn) {
 relayState = shouldBeOn;
 digitalWrite(RELAY_PIN, relayState ? LOW : HIGH);
 showNotification(relayState ? "Power Enabled" : "Power Disabled",
 relayState ? C_GREEN : C_RED);
 }
}

// ======================== WiFi ========================

void configureWiFi() {
 Serial.println("Connecting to WiFi...");
 WiFi.begin(ssid, password);

 tft.fillScreen(C_BLACK);
 tft.setTextSize(2);
 setTextColor(C_CYAN);
 tft.setCursor(20, 30);
 tft.print("Connecting WiFi");

 tft.setTextSize(1);
 setTextColor(C_WHITE);

 int dotCount = 0;
 int timeout = 0;
 while (WiFi.status() != WL_CONNECTED && timeout < 30) {
 delay(1000);
 Serial.print(".");
 tft.fillRect(20, 60, 280, 12, C_BLACK);
 tft.setCursor(20, 60);
 for (int i = 0; i <= dotCount; i++) tft.print(".");
 dotCount = (dotCount + 1) % 10;
 timeout++;
 }

 if (WiFi.status() == WL_CONNECTED) {
 tft.fillRect(20, 60, 280, 30, C_BLACK);
 setTextColor(C_GREEN);
 tft.setTextSize(2);
 tft.setCursor(20, 60);
 tft.print("Connected!");
 tft.setTextSize(1);
 tft.setCursor(20, 85);
 tft.print("IP: ");
 tft.print(WiFi.localIP().toString());
 Serial.println("\nWiFi Connected! IP: " + WiFi.localIP().toString());
 } else {
 tft.fillRect(20, 60, 280, 12, C_BLACK);
 setTextColor(C_RED);
 tft.setTextSize(2);
 tft.setCursor(20, 60);
 tft.print("WiFi Failed!");
 Serial.println("\nWiFi Failed!");
 }
 delay(1500);
}

void checkWiFiConnection() {
 if (millis() - lastWifiCheckTime >= WIFI_RECHECK) {
 lastWifiCheckTime = millis();
 if (WiFi.status() != WL_CONNECTED) {
 Serial.println("WiFi lost, reconnecting...");
 WiFi.reconnect();
 showNotification("WiFi Reconnecting...", C_YELLOW);
 }
 }
}

// ======================== DISPLAY FUNCTIONS ========================
// Redesigned for 320x240 (2.4" ILI9341)

void displayStartupSequence() {
 tft.fillScreen(C_BLACK);

 // Title
 tft.setTextSize(3);
 setTextColor(C_GREEN);
 int titleX = (SCREEN_W - 13 * 18) / 2; // Approximate centering
 tft.setCursor(titleX > 0 ? titleX : 10, 30);
 tft.print("ENERGY METER");

 // Subtitle
 tft.setTextSize(1);
 setTextColor(C_CYAN);
 tft.setCursor(80, 65);
 tft.print("Prepaid Smart Meter v2.0");

 // Booting text
 setTextColor(C_WHITE);
 tft.setCursor(20, 95);
 tft.print("Booting...");

 // Progress bar (wider for 320px screen)
 int barX = 20;
 int barY = 115;
 int barW = SCREEN_W - 40; // 280px wide
 int barH = 14;
 tft.drawRoundRect(barX, barY, barW, barH, 4, C_WHITE);

 for (int i = 0; i < barW - 6; i += 3) {
 tft.fillRoundRect(barX + 3, barY + 3, i, barH - 6, 2, C_BLUE);
 delay(15);
 }

 // Status messages
 int msgY = 145;
 setTextColor(C_WHITE);
 tft.setTextSize(1);

 clearArea(20, msgY, 280, 12);
 tft.setCursor(20, msgY);
 tft.print("Initializing sensors...");
 delay(300);

 clearArea(20, msgY, 280, 12);
 tft.setCursor(20, msgY);
 tft.print("Starting web server...");
 delay(300);

 clearArea(20, msgY, 280, 12);
 tft.setCursor(20, msgY);
 tft.print("Loading settings from EEPROM...");
 delay(300);

 clearArea(20, msgY, 280, 12);
 setTextColor(C_GREEN);
 tft.setCursor(20, msgY);
 tft.print("System Ready!");
 delay(500);
}

// Draw the layout (called once per page change)
void drawLayout() {
 tft.fillScreen(C_BLACK);

 if (displayPage == 0) {
 drawLiveDataPage();
 } else {
 drawAlertsPage();
 }
 layoutDrawn = true;
}

// Page 1: Live Data (Voltage, Current, Power, Energy, Balance, Status)
void drawLiveDataPage() {

 // ---- Header Bar ----
 tft.fillRoundRect(0, 0, SCREEN_W, HEADER_HEIGHT, 0, C_NAVY);
 tft.setTextSize(2);
 setTextColor(C_WHITE);
 tft.setCursor(10, 6);
 tft.print("ESP32 PREPAID METER");

 // Page indicator
 tft.setTextSize(1);
 setTextColor(C_CYAN);
 tft.setCursor(SCREEN_W - 24, 10);
 tft.print("1/2");

 // ---- Data Boxes (3 rows x 2 columns) ----
 int leftX = BOX_MARGIN;
 int rightX = BOX_MARGIN + BOX_WIDTH + COL_GAP;

 for (int row = 0; row < 3; row++) {
 int boxY = BOX_VERTICAL_START + (ROW_SPACING * row);

 // Left box
 tft.fillRoundRect(leftX, boxY, BOX_WIDTH, BOX_HEIGHT, BOX_ROUND_RADIUS, C_DARKBG);
 tft.drawRoundRect(leftX, boxY, BOX_WIDTH, BOX_HEIGHT, BOX_ROUND_RADIUS, C_DARKGRAY);

 // Right box
 tft.fillRoundRect(rightX, boxY, BOX_WIDTH, BOX_HEIGHT, BOX_ROUND_RADIUS, C_DARKBG);
 tft.drawRoundRect(rightX, boxY, BOX_WIDTH, BOX_HEIGHT, BOX_ROUND_RADIUS, C_DARKGRAY);
 }

 // ---- Labels ----
 tft.setTextSize(1);
 setTextColor(C_CYAN);

 // Row 0
 int row0Y = BOX_VERTICAL_START + LABEL_Y_OFFSET;
 tft.setCursor(leftX + 8, row0Y); tft.print("VOLTAGE");
 tft.setCursor(rightX + 8, row0Y); tft.print("CURRENT");

 // Row 1
 int row1Y = BOX_VERTICAL_START + ROW_SPACING + LABEL_Y_OFFSET;
 tft.setCursor(leftX + 8, row1Y); tft.print("POWER");
 tft.setCursor(rightX + 8, row1Y); tft.print("ENERGY");

 // Row 2
 int row2Y = BOX_VERTICAL_START + ROW_SPACING * 2 + LABEL_Y_OFFSET;
 tft.setCursor(leftX + 8, row2Y); tft.print("BALANCE");
 tft.setCursor(rightX + 8, row2Y); tft.print("STATUS");

 // ---- Footer outline ----
 tft.drawRoundRect(BOX_MARGIN, FOOTER_Y, SCREEN_W - 2 * BOX_MARGIN, FOOTER_HEIGHT, 4, C_DARKGRAY);

 // IP address in footer
 tft.setTextSize(1);
 setTextColor(C_GREEN);
 tft.setCursor(BOX_MARGIN + 4, FOOTER_Y + FOOTER_TEXT_OFFSET);
 tft.print("IP: ");
 if (WiFi.status() == WL_CONNECTED) {
 tft.print(ipAddressStr);
 } else {
 setTextColor(C_RED);
 tft.print("Not Connected");
 }

 // Reset text buffers
 memset(lastVoltageText, 0, sizeof(lastVoltageText));
 memset(lastCurrentText, 0, sizeof(lastCurrentText));
 memset(lastPowerText, 0, sizeof(lastPowerText));
 memset(lastEnergyText, 0, sizeof(lastEnergyText));
 memset(lastBalanceText, 0, sizeof(lastBalanceText));
 memset(lastStatusText, 0, sizeof(lastStatusText));
}

// Page 2: Alerts & Thresholds
void drawAlertsPage() {

 // Header
 tft.fillRoundRect(0, 0, SCREEN_W, HEADER_HEIGHT, 0, C_NAVY);
 tft.setTextSize(2);
 setTextColor(C_WHITE);
 tft.setCursor(10, 6);
 tft.print("ALERTS & SETTINGS");

 tft.setTextSize(1);
 setTextColor(C_CYAN);
 tft.setCursor(SCREEN_W - 24, 10);
 tft.print("2/2");

 // Separator
 tft.drawFastHLine(0, HEADER_HEIGHT + 2, SCREEN_W, C_DARKGRAY);

 // Left column: Thresholds
 int labelX = 15;
 int valueX = 180;
 int startY = 45;
 int lineH = 22;

 tft.setTextSize(1);
 setTextColor(C_YELLOW);
 tft.setCursor(labelX, startY);
 tft.print("-- THRESHOLDS --");

 setTextColor(C_CYAN);
 tft.setCursor(labelX, startY + lineH);
 tft.print("Over Voltage Limit:");

 tft.setCursor(labelX, startY + lineH * 2);
 tft.print("Over Current Limit:");

 tft.setCursor(labelX, startY + lineH * 3);
 tft.print("Theft Current:");

 tft.setCursor(labelX, startY + lineH * 4);
 tft.print("Min Balance:");

 tft.setCursor(labelX, startY + lineH * 5);
 tft.print("Cost per kWh:");

 // Right side: Status
 setTextColor(C_YELLOW);
 tft.setCursor(labelX, startY + lineH * 7);
 tft.print("-- SYSTEM STATUS --");

 setTextColor(C_CYAN);
 tft.setCursor(labelX, startY + lineH * 8);
 tft.print("Relay:");

 tft.setCursor(labelX + 130, startY + lineH * 8);
 tft.print("PZEM:");

 tft.setCursor(labelX, startY + lineH * 9);
 tft.print("Fault:");

 tft.setCursor(labelX + 130, startY + lineH * 9);
 tft.print("Theft:");

 // Footer
 tft.drawRoundRect(BOX_MARGIN, FOOTER_Y, SCREEN_W - 2 * BOX_MARGIN, FOOTER_HEIGHT, 4, C_DARKGRAY);
 tft.setTextSize(1);
 setTextColor(C_GREEN);
 tft.setCursor(BOX_MARGIN + 4, FOOTER_Y + FOOTER_TEXT_OFFSET);
 tft.print("IP: ");
 if (WiFi.status() == WL_CONNECTED) {
 tft.print(ipAddressStr);
 } else {
 setTextColor(C_RED);
 tft.print("Not Connected");
 }
}

// Update dynamic values on current page
void updateDisplayValues() {
 char newText[20];

 if (displayPage == 0) {
 // ---- LIVE DATA PAGE ----
 int leftX = BOX_MARGIN;
 int rightX = BOX_MARGIN + BOX_WIDTH + COL_GAP;
 int valW = BOX_WIDTH - 16; // Width to clear for value area
 int valH = 18; // Height of value text (size 2)

 // ---- Row 0: Voltage (left) ----
 int row0ValY = BOX_VERTICAL_START + VALUE_Y_OFFSET;
 tft.fillRect(leftX + 8, row0ValY, valW, valH, C_DARKBG);
 tft.setTextSize(2);
 setTextColor(C_WHITE);
 tft.setCursor(leftX + 8, row0ValY);
 if (readings.isValid) {
 sprintf(newText, "%.1f V", readings.voltage);
 } else {
 strcpy(newText, "0.0 V");
 }
 tft.print(newText);

 // ---- Row 0: Current (right) ----
 tft.fillRect(rightX + 8, row0ValY, valW, valH, C_DARKBG);
 tft.setCursor(rightX + 8, row0ValY);
 if (readings.isValid) {
 sprintf(newText, "%.3f A", readings.current);
 } else {
 strcpy(newText, "0.000 A");
 }
 tft.print(newText);

 // ---- Row 1: Power (left) ----
 int row1ValY = BOX_VERTICAL_START + ROW_SPACING + VALUE_Y_OFFSET;
 tft.fillRect(leftX + 8, row1ValY, valW, valH, C_DARKBG);
 tft.setCursor(leftX + 8, row1ValY);
 if (readings.isValid) {
 sprintf(newText, "%.1f W", readings.power);
 } else {
 strcpy(newText, "0.0 W");
 }
 tft.print(newText);

 // ---- Row 1: Energy (right) ----
 tft.fillRect(rightX + 8, row1ValY, valW, valH, C_DARKBG);
 tft.setCursor(rightX + 8, row1ValY);
 if (readings.isValid) {
 sprintf(newText, "%.2f kWh", readings.energy);
 } else {
 strcpy(newText, "0.00 kWh");
 }
 tft.print(newText);

 // ---- Row 2: Balance (left) ----
 int row2ValY = BOX_VERTICAL_START + ROW_SPACING * 2 + VALUE_Y_OFFSET;
 tft.fillRect(leftX + 8, row2ValY, valW, valH, C_DARKBG);
 setTextColor(C_GREEN);
 tft.setCursor(leftX + 8, row2ValY);
 sprintf(newText, "%.2f Rs", balance);
 tft.print(newText);

 // ---- Row 2: Status (right) ----
 tft.fillRect(rightX + 8, row2ValY, valW, valH, C_DARKBG);
 tft.setCursor(rightX + 8, row2ValY);

 if (balance <= minimumBalance) {
 setTextColor(C_RED);
 strcpy(newText, "LOW BAL");
 } else if (faultDetected) {
 setTextColor(C_RED);
 strcpy(newText, "FAULT!");
 } else if (theftDetected) {
 setTextColor(C_ORANGE);
 strcpy(newText, "THEFT!");
 } else if (!pzemConnected) {
 setTextColor(C_RED);
 strcpy(newText, "PZEM OFF");
 } else if (relayState) {
 setTextColor(C_GREEN);
 strcpy(newText, "ACTIVE");
 } else {
 setTextColor(C_DARKGRAY);
 strcpy(newText, "OFF");
 }
 tft.print(newText);

 } else if (displayPage == 1) {
 // ---- ALERTS PAGE ----
 int valueX = 180;
 int startY = 45;
 int lineH = 22;

 tft.setTextSize(1);

 // Threshold values
 setTextColor(C_WHITE);
 tft.fillRect(valueX, startY + lineH, 120, 10, C_BLACK);
 tft.setCursor(valueX, startY + lineH);
 sprintf(newText, "%.1f V", overVoltageThreshold);
 tft.print(newText);

 tft.fillRect(valueX, startY + lineH * 2, 120, 10, C_BLACK);
 tft.setCursor(valueX, startY + lineH * 2);
 sprintf(newText, "%.2f A", overCurrentThreshold);
 tft.print(newText);

 tft.fillRect(valueX, startY + lineH * 3, 120, 10, C_BLACK);
 tft.setCursor(valueX, startY + lineH * 3);
 sprintf(newText, "%.3f A", theftCurrentThreshold);
 tft.print(newText);

 tft.fillRect(valueX, startY + lineH * 4, 120, 10, C_BLACK);
 tft.setCursor(valueX, startY + lineH * 4);
 sprintf(newText, "%.2f Rs", minimumBalance);
 tft.print(newText);

 tft.fillRect(valueX, startY + lineH * 5, 120, 10, C_BLACK);
 tft.setCursor(valueX, startY + lineH * 5);
 sprintf(newText, "%.2f Rs", costPerKWh);
 tft.print(newText);

 // System status values
 int statusValX1 = 60;
 int statusValX2 = 190;

 // Relay status
 tft.fillRect(statusValX1, startY + lineH * 8, 60, 10, C_BLACK);
 tft.setCursor(statusValX1, startY + lineH * 8);
 setTextColor(relayState ? C_GREEN : C_RED);
 tft.print(relayState ? "ON" : "OFF");

 // PZEM status
 tft.fillRect(statusValX2, startY + lineH * 8, 60, 10, C_BLACK);
 tft.setCursor(statusValX2, startY + lineH * 8);
 setTextColor(pzemConnected ? C_GREEN : C_RED);
 tft.print(pzemConnected ? "OK" : "FAIL");

 // Fault status
 tft.fillRect(statusValX1, startY + lineH * 9, 60, 10, C_BLACK);
 tft.setCursor(statusValX1, startY + lineH * 9);
 setTextColor(faultDetected ? C_RED : C_GREEN);
 tft.print(faultDetected ? "YES" : "NO");

 // Theft status
 tft.fillRect(statusValX2, startY + lineH * 9, 60, 10, C_BLACK);
 tft.setCursor(statusValX2, startY + lineH * 9);
 setTextColor(theftDetected ? C_RED : C_GREEN);
 tft.print(theftDetected ? "YES" : "NO");
 }

 // ---- Notification Area (shared between pages) ----
 static unsigned long lastNotifUpdate = 0;
 static char lastNotifText[40] = "";

 if (notificationEndTime > 0 && millis() < notificationEndTime) {
 if (strcmp(currentNotification.c_str(), lastNotifText) != 0 ||
 millis() - lastNotifUpdate > 500) {
 tft.fillRect(BOX_MARGIN, FOOTER_Y, SCREEN_W - 2 * BOX_MARGIN, FOOTER_HEIGHT, C_BLACK);
 tft.drawRoundRect(BOX_MARGIN, FOOTER_Y, SCREEN_W - 2 * BOX_MARGIN, FOOTER_HEIGHT, 4, C_DARKGRAY);
 tft.setTextSize(1);
 setTextColor(notificationColor);
 tft.setCursor(BOX_MARGIN + 4, FOOTER_Y + FOOTER_TEXT_OFFSET);
 tft.print(currentNotification);
 strncpy(lastNotifText, currentNotification.c_str(), sizeof(lastNotifText) - 1);
 lastNotifUpdate = millis();
 }
 } else if (notificationEndTime > 0 && millis() >= notificationEndTime) {
 clearNotification();
 lastNotifText[0] = '\0';
 }
}

// ======================== WEB SERVER HANDLERS ========================

void handleRoot() {
 if (!server.authenticate(admin_username, admin_password))
 return server.requestAuthentication();
 server.send(200, "text/html", index_html);
}

void handleLogin() {
 if (server.method() != HTTP_POST) {
 server.send(405, "text/plain", "Method Not Allowed");
 return;
 }
 if (server.arg("username") == admin_username &&
 server.arg("password") == admin_password) {
 server.sendHeader("Location", "/");
 server.send(303);
 } else {
 server.sendHeader("Location", "/login?error=1");
 server.send(303);
 }
}

void handleData() {
 if (!server.authenticate(admin_username, admin_password))
 return server.requestAuthentication();

 DynamicJsonDocument doc(1024);
 doc["isValid"] = readings.isValid;
 doc["voltage"] = readings.isValid ? readings.voltage : 0.0;
 doc["current"] = readings.isValid ? readings.current : 0.0;
 doc["power"] = readings.isValid ? readings.power : 0.0;
 doc["energy"] = readings.isValid ? readings.energy : 0.0;
 doc["balance"] = balance;
 doc["relayState"] = relayState;
 doc["faultDetected"] = faultDetected;
 doc["theftDetected"] = theftDetected;
 doc["overVoltageThreshold"] = overVoltageThreshold;
 doc["overCurrentThreshold"] = overCurrentThreshold;
 doc["theftCurrentThreshold"] = theftCurrentThreshold;
 doc["minimumBalance"] = minimumBalance;
 doc["costPerKWh"] = costPerKWh;
 doc["manualOverride"] = manualOverride;

 String response;
 serializeJson(doc, response);
 server.send(200, "application/json", response);
}

void handleRecharge() {
 if (!server.authenticate(admin_username, admin_password)) {
 server.send(401, "text/plain", "Unauthorized");
 return;
 }
 if (server.hasArg("amount")) {
 float amount = server.arg("amount").toFloat();
 if (amount > 0) {
 balance += amount;
 saveBalance();
 String resp = "{\"success\":true,\"balance\":" + String(balance, 2) + "}";
 server.send(200, "application/json", resp);
 showNotification("Recharged: Rs" + String(amount, 2), C_GREEN);
 return;
 }
 }
 server.send(400, "application/json", "{\"success\":false,\"message\":\"Invalid amount\"}");
}

void handleSetRelay() {
 if (!server.authenticate(admin_username, admin_password)) {
 server.send(401, "text/plain", "Unauthorized");
 return;
 }
 if (server.hasArg("state") && server.hasArg("override")) {
 int state = server.arg("state").toInt();
 int override_val = server.arg("override").toInt();
 bool success = false;

 if (state == 0) {
 relayState = false;
 digitalWrite(RELAY_PIN, HIGH);
 success = true;
 manualOverride = (override_val == 1);
 showNotification("Power OFF", C_RED);
 } else if (state == 1) {
 if (balance > minimumBalance && !faultDetected) {
 relayState = true;
 digitalWrite(RELAY_PIN, LOW);
 success = true;
 manualOverride = false;
 showNotification("Power ON", C_GREEN);
 }
 }
 server.send(200, "application/json",
 "{\"success\":" + String(success ? "true" : "false") + "}");
 return;
 }
 server.send(400, "application/json", "{\"success\":false,\"message\":\"Missing params\"}");
}

void handleSetThresholds() {
 if (!server.authenticate(admin_username, admin_password)) {
 server.send(401, "text/plain", "Unauthorized");
 return;
 }
 DynamicJsonDocument doc(512);
 DeserializationError error = deserializeJson(doc, server.arg("plain"));
 if (error) {
 server.send(400, "application/json", "{\"success\":false,\"message\":\"Invalid JSON\"}");
 return;
 }
 if (doc.containsKey("overVoltage")) overVoltageThreshold = doc["overVoltage"].as<float>();
 if (doc.containsKey("overCurrent")) overCurrentThreshold = doc["overCurrent"].as<float>();
 if (doc.containsKey("theftCurrent")) theftCurrentThreshold = doc["theftCurrent"].as<float>();
 if (doc.containsKey("minBalance")) minimumBalance = doc["minBalance"].as<float>();
 if (doc.containsKey("costPerKWh")) costPerKWh = doc["costPerKWh"].as<float>();

 saveThresholds();
 server.send(200, "application/json", "{\"success\":true}");
 showNotification("Thresholds Updated", C_GREEN);
}

void handleReset() {
 if (!server.authenticate(admin_username, admin_password)) {
 server.send(401, "text/plain", "Unauthorized");
 return;
 }
 bool success = pzem.resetEnergy();
 lastEnergy = 0.0;
 saveBalance();
 server.send(200, "application/json",
 "{\"success\":" + String(success ? "true" : "false") + "}");
 showNotification(success ? "Energy Reset" : "Reset Failed",
 success ? C_YELLOW : C_RED);
}

void handleFactoryReset() {
 if (!server.authenticate(admin_username, admin_password)) {
 server.send(401, "text/plain", "Unauthorized");
 return;
 }
 resetEEPROMToDefaults();
 showNotification("Factory Resetting...", C_YELLOW, 2000);
 delay(2000);
 server.send(200, "application/json", "{\"success\":true}");
 ESP.restart();
}

void handleNotFound() {
 server.send(404, "text/plain", "404: Not found");
}

// ======================== SETUP ========================

void setup() {
 Serial.begin(115200);
 delay(500);

 // EEPROM
 EEPROM.begin(EEPROM_SIZE);

 // Relay
 pinMode(RELAY_PIN, OUTPUT);
 digitalWrite(RELAY_PIN, relayState ? LOW : HIGH);

 // Button
 pinMode(BUTTON_PIN, INPUT_PULLUP);

 // ---- TFT INITIALIZATION (TFT_eSPI for ILI9341 Parallel) ----
 tft.init();
 tft.setRotation(1); // Landscape: 320x240
 tft.fillScreen(C_BLACK);
 tft.setTextWrap(false);

 // Startup animation
 displayStartupSequence();

 // Load saved data
 loadBalance();
 loadThresholds();

 // WiFi
 configureWiFi();

 if (WiFi.status() == WL_CONNECTED) {
 ipAddressStr = WiFi.localIP().toString();
 showNotification("IP: " + ipAddressStr, C_GREEN, 5000);
 } else {
 showNotification("WiFi Failed!", C_RED, 5000);
 }

 // Web server routes
 server.on("/", HTTP_GET, handleRoot);
 server.on("/login", HTTP_GET, []() {
 server.send(200, "text/html", login_html);
 });
 server.on("/login", HTTP_POST, handleLogin);
 server.on("/data", HTTP_GET, handleData);
 server.on("/recharge", HTTP_POST, handleRecharge);
 server.on("/reset", HTTP_POST, handleReset);
 server.on("/setRelay", HTTP_POST, handleSetRelay);
 server.on("/setThresholds", HTTP_POST, handleSetThresholds);
 server.on("/factoryReset", HTTP_POST, handleFactoryReset);
 server.onNotFound(handleNotFound);

 server.begin();
 showNotification("System Ready!", C_GREEN, 3000);
}

// ======================== MAIN LOOP ========================

void loop() {
 server.handleClient();

 // ---- PZEM Reading (every 2 seconds) ----
 if (millis() - lastReadTime >= measurementInterval) {
 readPzemData();
 lastReadTime = millis();
 checkFaultsAndTheft();
 controlRelay();
 }

 // ---- Balance Update (every 60 seconds) ----
 if (millis() - balanceUpdateTime >= BALANCE_INTERVAL) {
 updateBalance();
 balanceUpdateTime = millis();
 saveBalance();
 }

 // ---- Button Handling ----
 int reading = digitalRead(BUTTON_PIN);
 bool currentBtnState = (reading == LOW); // Active low

 if (currentBtnState && !lastButtonState) {
 if (millis() - lastButtonPress > debounceDelay) {
 lastButtonPress = millis();
 buttonPressStartTime = millis();
 manualRelayControlActive = true;
 }
 } else if (!currentBtnState && lastButtonState) {
 if (manualRelayControlActive) {
 if (millis() - buttonPressStartTime >= 1000) {
 // Long press: toggle relay manually
 manualOverride = !manualOverride;
 relayState = !relayState;
 digitalWrite(RELAY_PIN, relayState ? LOW : HIGH);
 showNotification(relayState ? "Manual Relay ON" : "Manual Relay OFF", C_YELLOW);
 } else {
 // Short press: change display page
 displayPage = (displayPage + 1) % 2;
 pageChangeTime = millis();
 layoutDrawn = false;
 }
 manualRelayControlActive = false;
 }
 }
 lastButtonState = currentBtnState;

 // ---- Screen Refresh (every 1 second) ----
 if (millis() - screenRefreshTime >= SCREEN_REFRESH) {
 screenRefreshTime = millis();

 if (!layoutDrawn) {
 drawLayout();
 }
 updateDisplayValues();
 }

 // ---- Clear expired notification ----
 if (notificationEndTime > 0 && millis() >= notificationEndTime) {
 clearNotification();
 }

 // ---- Periodic notifications (every 5 minutes) ----
 if (millis() - lastNotificationTime >= NOTIF_INTERVAL) {
 if (faultDetected)
 showNotification("Fault Detected! Check System.", C_RED);
 else if (theftDetected)
 showNotification("Theft Detected! Investigate.", C_RED);
 else if (balance <= minimumBalance)
 showNotification("Low Balance! Recharge Soon.", C_YELLOW);
 else if (!pzemConnected)
 showNotification("PZEM Disconnected!", C_RED);
 else if (WiFi.status() != WL_CONNECTED)
 showNotification("WiFi Disconnected!", C_RED);

 lastNotificationTime = millis();
 }

 // ---- WiFi auto-reconnect ----
 checkWiFiConnection();
}