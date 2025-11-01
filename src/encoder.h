#ifndef ENCODER_H
#define ENCODER_H

#include <Arduino.h>

// ============================================================================
// ENCODER CONFIGURATION
// ============================================================================

#define ENCODER_CLK_PIN 2      // A2 on MCP23017
#define ENCODER_DT_PIN 1       // A1 on MCP23017
#define ENCODER_SW_PIN 3       // A3 on MCP23017
#define STATE_DEBOUNCE 30      // ms between state transitions
#define CLICK_TIMEOUT 500      // ms timeout between clicks
#define LONG_PRESS_DURATION 3000  // 3 seconds for long press

// ============================================================================
// ENCODER STATE MACHINE
// ============================================================================

struct EncoderState {
    int prevState;             // Previous 2-bit state (CLK + DT)
    unsigned long lastChangeTime;
    int stepsDetected;         // Counter for half-steps (0-3)
};

extern EncoderState encoderState;

// ============================================================================
// ENCODER FUNCTION DECLARATIONS
// ============================================================================

/**
 * Initialize rotary encoder (MCP23017 pins)
 * Call this in setup()
 */
void initEncoder();

/**
 * Handle all rotary encoder input
 * Processes both rotation and button press
 * Call this every loop iteration
 */
void handleRotaryEncoder();

/**
 * Handle rotary encoder rotation
 * Updates message index based on direction
 * Called internally by handleRotaryEncoder()
 */
void handleEncoderRotation();

/**
 * Handle rotary encoder button press
 * Detects single click, double click, and long press
 * Called internally by handleRotaryEncoder()
 */
void handleEncoderButton();

/**
 * Handle rotation in confirmation dialogs
 * Moves selection between Yes/No options
 * Called internally by handleRotaryEncoder()
 */
void handleConfirmationDialogRotation();

#endif // ENCODER_H