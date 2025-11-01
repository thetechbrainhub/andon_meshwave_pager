#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include <Preferences.h>

// ============================================================================
// CONFIGURATION STRUCT
// ============================================================================

struct Config {
    uint16_t buzzer_duration;
    uint8_t display_contrast;
    uint16_t screensaver_timeout;
    char magic_word[8];
} ;

// Global config instance
extern Config config;
extern Preferences prefs;

// ============================================================================
// CONFIG FUNCTION DECLARATIONS
// ============================================================================

/**
 * Load configuration from NVS (persistent storage)
 * Sets defaults if not previously saved
 */
void loadConfig();

/**
 * Save configuration to NVS (persistent storage)
 * Persists across power cycles
 */
void saveConfig();

#endif // CONFIG_H