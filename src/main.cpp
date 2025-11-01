/*
 * Andon System - Display Message Receiver via UART1 + OTA CONFIG
 * Platform: XIAO ESP32S3
 * 
 * Modular architecture with separate files for each major component
 */

#include <Arduino.h>
#include <HardwareSerial.h>
#include <Wire.h>
#include <Adafruit_MCP23X17.h>

// Modules
#include "config.h"
#include "modal.h"
#include "buzzer.h"
#include "messages.h"
#include "encoder.h"
#include "serial.h"
#include "handlers.h"
#include "display.h"

// ============================================================================
// PIN DEFINITIONS
// ============================================================================

#define SDA_PIN 5
#define SCL_PIN 6
#define DISPLAY_SDA_PIN 1
#define DISPLAY_SCL_PIN 2

// ============================================================================
// GLOBAL INSTANCES
// ============================================================================

Adafruit_MCP23X17 mcp;

// UI State
enum UIState {
    STATE_VIEW,
    STATE_DELETE_CONFIRM,
    STATE_CLEAR_CONFIRM
};
UIState uiState = STATE_VIEW;
int confirmSelection = 0;

// System state
bool systemReady = false;

// ============================================================================
// SETUP & LOOP
// ============================================================================

void setup() {
    Serial.begin(115200);
    unsigned long serialTimeout = millis() + 2000;
    while (!Serial && millis() < serialTimeout) {
        delay(10);
    }
    
    // Initialize display
    initDisplay();
    
    Serial.println("=== Andon System - Message Receiver (MODULAR) ===");
    Serial.println("Display: SSD1309 2.42\" OLED 128x64");
    Serial.println("Rotary Encoder: KY-040 with Grey Code State Machine");
    Serial.println("Buzzer: GPIO 3 (Direct ESP32-S3)");
    Serial.println("Architecture: Modular design");
    
    // Initialize buzzer
    initBuzzer();
    
    // Initialize I2C
    Wire.begin(SDA_PIN, SCL_PIN);
    Serial.printf("I2C initialized: SDA=GPIO%d, SCL=GPIO%d\n", SDA_PIN, SCL_PIN);
    
    delay(100);
    
    // Initialize MCP23017
    Serial.println("Attempting to initialize MCP23017...");
    if (!mcp.begin_I2C(0x20)) {
        Serial.println("ERROR: MCP23017 initialization failed!");
        display.clearBuffer();
        display.setFont(u8g2_font_6x10_tf);
        display.drawStr(15, 32, "MCP23017");
        display.drawStr(20, 48, "Failed!");
        display.sendBuffer();
        delay(3000);
    } else {
        Serial.println("MCP23017 successfully initialized!");
    }
    
    // Initialize encoder
    initEncoder();
    
    // Load configuration
    loadConfig();
    
    // Apply loaded config
    buzzerDuration = config.buzzer_duration;
    display.setContrast(config.display_contrast);
    
    // Load messages
    loadMessages();
    
    // Initialize serial
    SerialExt.begin(115200, SERIAL_8N1, 44, 43);
    Serial.println("SerialExt initialized (UART1 @ 115200 baud)");
    initSerialExt();
    
    Serial.println("System started - waiting for messages");
    updateDisplay();
    
    delay(3000);
    
    lastActivityTime = millis();
    
    systemReady = true;
    Serial.println("System ready - alarms enabled for new messages only");
}

void loop() {
    unsigned long now = millis();
    
    // Screensaver check
    if (systemReady && screenActive && (now - lastActivityTime > SCREENSAVER_TIMEOUT)) {
        display.clearBuffer();
        display.sendBuffer();
        display.setPowerSave(1);
        screenActive = false;
        Serial.println("💤 Screensaver: Display off (loop check)");
    }
    
    // Handle buzzer alarm
    if (buzzerState == BUZZER_ALARMING) {
        handleBuzzerAlarm();
    }
    
    // Handle encoder input
    handleRotaryEncoder();
    
    // Handle serial input
    handleSerialExtInput();
    
    // Check for message timeout
    if (systemReady && receivedChars.length() > 0 && (now - lastCharTime) > CHAR_TIMEOUT) {
        Serial.println("Timeout: Processing message");
        processReceivedJSON();
    }
    
    delay(10);
}