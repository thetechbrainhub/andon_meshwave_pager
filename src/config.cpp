#include "config.h"

// ============================================================================
// GLOBAL INSTANCES
// ============================================================================

Config config;
Preferences prefs;

// ============================================================================
// CONFIG PERSISTENCE
// ============================================================================

void saveConfig() {
    prefs.begin("config", false);
    prefs.putUShort("buzzer_dur", config.buzzer_duration);
    prefs.putUChar("contrast", config.display_contrast);
    prefs.putUShort("screensaver", config.screensaver_timeout);
    prefs.putString("magic", config.magic_word);
    prefs.end();
    
    Serial.println("💾 Config saved to NVS (persistent)");
}

void loadConfig() {
    prefs.begin("config", true);
    config.buzzer_duration = prefs.getUShort("buzzer_dur", 5000);
    config.display_contrast = prefs.getUChar("contrast", 128);
    config.screensaver_timeout = prefs.getUShort("screensaver", 60000);
    
    String magicStr = prefs.getString("magic", "MW01");
    strncpy(config.magic_word, magicStr.c_str(), 7);
    config.magic_word[7] = '\0';
    
    prefs.end();
    
    Serial.println("📖 Config loaded from NVS:");
    Serial.printf("  ✓ buzzer_duration: %d ms\n", config.buzzer_duration);
    Serial.printf("  ✓ display_contrast: %d\n", config.display_contrast);
    Serial.printf("  ✓ screensaver_timeout: %d ms\n", config.screensaver_timeout);
    Serial.printf("  ✓ magic_word: %s\n", config.magic_word);
}