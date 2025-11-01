#include "handlers.h"
#include "config.h"
#include "modal.h"
#include <ArduinoJson.h>
#include <cstdio>

// ============================================================================
// CONFIG COMMAND HANDLER
// ============================================================================

void handleConfigCommand(String jsonStr) {
    StaticJsonDocument<512> doc;
    DeserializationError error = deserializeJson(doc, jsonStr);
    
    if (error) {
        Serial.printf("❌ JSON Error: %s\n", error.c_str());
        showModal("ERROR", "JSON", "Invalid");
        return;
    }
    
    String cmd = doc["CMD"];
    
    if (cmd == "SET") {
        String key = doc["KEY"];
        
        if (key == "buzzer_duration") {
            uint16_t value = doc["VALUE"];
            
            if (value < 100 || value > 20000) {
                showModal("ERROR", "Range:", "100-20000ms");
                Serial.printf("❌ buzzer_duration out of range: %d\n", value);
                return;
            }
            
            config.buzzer_duration = value;
            saveConfig();
            
            char detail[30];
            sprintf(detail, "%d ms", value);
            showModal("OK", "Buzzer Duration", detail);
            Serial.printf("✓ buzzer_duration: %d ms\n", value);
            
        } 
        else if (key == "display_contrast") {
            uint8_t value = doc["VALUE"];
            
            if (value > 255) {
                showModal("ERROR", "Range:", "0-255");
                return;
            }
            
            config.display_contrast = value;
            display.setContrast(value);
            saveConfig();
            
            char detail[30];
            sprintf(detail, "%d (%d%%)", value, (value * 100) / 255);
            showModal("OK", "Contrast", detail);
            Serial.printf("✓ display_contrast: %d\n", value);
            
        } 
        else if (key == "screensaver_timeout") {
            uint16_t value = doc["VALUE"];
            
            if (value < 5000 || value > 600000) {
                showModal("ERROR", "Range:", "5s-10min");
                return;
            }
            
            config.screensaver_timeout = value;
            saveConfig();
            
            char detail[30];
            sprintf(detail, "%d sec", value / 1000);
            showModal("OK", "Screensaver", detail);
            Serial.printf("✓ screensaver_timeout: %d ms\n", value);
            
        } 
        else if (key == "magic_word") {
            String value = doc["VALUE"];
            
            if (value.length() < 2 || value.length() > 7) {
                showModal("ERROR", "Length:", "2-7 chars");
                return;
            }
            
            strncpy(config.magic_word, value.c_str(), 7);
            config.magic_word[7] = '\0';
            saveConfig();
            
            char detail[20];
            sprintf(detail, "%s", config.magic_word);
            showModal("OK", "Magic Word", detail);
            Serial.printf("✓ magic_word: %s\n", config.magic_word);
            
        } 
        else {
            showModal("ERROR", "Unknown", key.c_str());
            Serial.printf("❌ Unknown key: %s\n", key.c_str());
        }
        
    } 
    else if (cmd == "GET") {
        String key = doc["KEY"];
        
        if (key == "buzzer_duration") {
            char detail[30];
            sprintf(detail, "%d", config.buzzer_duration);
            showModal("INFO", "Buzzer Duration", detail);
        }
        else if (key == "display_contrast") {
            char detail[30];
            sprintf(detail, "%d", config.display_contrast);
            showModal("INFO", "Contrast", detail);
        }
        else if (key == "screensaver_timeout") {
            char detail[30];
            sprintf(detail, "%d", config.screensaver_timeout);
            showModal("INFO", "Screensaver", detail);
        }
        else if (key == "magic_word") {
            showModal("INFO", "Magic Word", config.magic_word);
        }
        
    } 
    else if (cmd == "STATUS") {
        Serial.println("📋 Configuration Status:");
        Serial.printf("  buzzer_duration: %d ms\n", config.buzzer_duration);
        Serial.printf("  display_contrast: %d\n", config.display_contrast);
        Serial.printf("  screensaver_timeout: %d ms\n", config.screensaver_timeout);
        Serial.printf("  magic_word: %s\n", config.magic_word);
        
        showModal("STATUS", "Sent to", "Serial");
    }
}