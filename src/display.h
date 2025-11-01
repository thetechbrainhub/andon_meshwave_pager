#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>
#include <U8g2lib.h>

// ============================================================================
// DISPLAY CONFIGURATION
// ============================================================================

#define SCREENSAVER_TIMEOUT 60000  // ms - inactivity before screensaver

// Global display instance
extern U8G2_SSD1309_128X64_NONAME0_F_SW_I2C display;

// Display state
extern unsigned long lastActivityTime;
extern bool screenActive;

// ============================================================================
// DISPLAY FUNCTION DECLARATIONS
// ============================================================================

/**
 * Initialize display
 * Call this in setup()
 */
void initDisplay();

/**
 * Update and render display
 * Handles screensaver timeout, modal dialogs, and message rendering
 * Call this every time display needs refresh
 */
void updateDisplay();

#endif // DISPLAY_H