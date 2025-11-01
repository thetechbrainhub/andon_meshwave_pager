#include "serial.h"
#include "config.h"
#include "modal.h"
#include "messages.h"
#include "buzzer.h"
#include "handlers.h"
#include <cstring>

// Forward declarations for functions in other modules
extern void updateDisplay();
extern void startAlarmSequence();
extern unsigned long lastActivityTime;
extern bool screenActive;
extern bool systemReady;

// ============================================================================
// GLOBAL INSTANCES
// ============================================================================

HardwareSerial SerialExt(1);
std::string receivedChars = "";
unsigned long lastCharTime = 0;

// ============================================================================
// SERIAL FUNCTIONS
// ============================================================================

void initSerialExt() {
    Serial.println("\n=== Serial Configuration ===");
    Serial.println("SerialExt (UART1) - GPIO43/44 @ 115200 baud:");
    Serial.println("  RX (GPIO44): Receives messages from secondary MCU");
    Serial.println("  Config commands (JSON): No magic word needed");
    Serial.println("  Normal messages: Requires magic word prefix");
    Serial.println("===========================\n");
}

void processReceivedJSON() {
    if (receivedChars.length() == 0) {
        return;
    }
    
    String msg(receivedChars.c_str());
    msg.trim();
    
    // ===== CONFIG COMMANDS (HIGHEST PRIORITY - NO MAGIC WORD NEEDED!) =====
    // Find JSON anywhere in string (can have junk prefix like "cb70: ")
    int jsonStart = msg.indexOf('{');
    if (jsonStart >= 0 && msg.indexOf("\"CMD\"") >= 0) {
        // Extract only JSON part
        String jsonOnly = msg.substring(jsonStart);
        // Find closing }
        int jsonEnd = jsonOnly.indexOf('}');
        if (jsonEnd >= 0) {
            jsonOnly = jsonOnly.substring(0, jsonEnd + 1);
        }
        
        Serial.printf("🔧 CONFIG COMMAND detected: %s\n", jsonOnly.c_str());
        handleConfigCommand(jsonOnly);
        
        // Update display so modal is visible
        lastActivityTime = millis();
        if (!screenActive) {
            screenActive = true;
            display.setPowerSave(0);
        }
        updateDisplay();
        
        receivedChars = "";
        return;
    }
    
    // ===== DEBUG MESSAGE FILTER =====
    if (msg.length() == 0 || 
        msg[0] == '[' || 
        msg[0] == 'E' || 
        msg[0] == 'W' || 
        msg[0] == 'I' ||
        msg.indexOf("esp32") >= 0 ||
        msg.indexOf("file:") >= 0 ||
        msg.indexOf("Wire.cpp") >= 0 ||
        msg.indexOf("spi_flash") >= 0 ||
        msg.indexOf("esp_err_t") >= 0 ||
        msg.indexOf("Initialising") >= 0 ||
        msg.indexOf("Bus already") >= 0) {
        
        Serial.printf("🔇 DEBUG MSG FILTERED: %s\n", msg.c_str());
        receivedChars = "";
        return;
    }
    
    // ===== NORMAL MESSAGES (need Magic Word) =====
    int magicWordPos = msg.indexOf(config.magic_word);
    
    if (magicWordPos < 0) {
        Serial.printf("❌ MAGIC WORD MISSING: Expected '%s' - Rejected: %s\n", 
                     config.magic_word, msg.c_str());
        receivedChars = "";
        return;
    }
    
    String cleanMsg = msg.substring(magicWordPos + strlen(config.magic_word));
    cleanMsg.trim();
    
    Serial.printf("✓ MESSAGE RECEIVED: %s\n", cleanMsg.c_str());
    
    addMessage(cleanMsg);
    
    if (!screenActive) {
        Serial.println("⏰ Wakeup: New message received");
        screenActive = true;
        display.setPowerSave(0);
    }
    
    lastActivityTime = millis();
    updateDisplay();
    
    // Trigger alarm only after system ready
    if (systemReady) {
        Serial.println("🚨 ALARM: New message received!");
        startAlarmSequence();
    }
    
    receivedChars = "";
}

void handleSerialExtInput() {
    // Ignore all serial input until system ready
    if (!systemReady) {
        while (SerialExt.available()) {
            SerialExt.read();
        }
        while (Serial.available()) {
            Serial.read();
        }
        receivedChars = "";
        return;
    }
    
    // Read from SerialExt (UART1)
    while (SerialExt.available()) {
        char c = SerialExt.read();
        receivedChars += c;
        lastCharTime = millis();
        
        // Process on newline or closing brace
        if (c == '\n' || c == '}') {
            processReceivedJSON();
        }
    }
    
    // Read from Serial (USB debug)
    while (Serial.available()) {
        char c = Serial.read();
        receivedChars += c;
        lastCharTime = millis();
        
        // Process on newline or closing brace
        if (c == '\n' || c == '}') {
            processReceivedJSON();
        }
    }
}