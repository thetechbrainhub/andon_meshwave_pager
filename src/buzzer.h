#ifndef BUZZER_H
#define BUZZER_H

#include <Arduino.h>

// ============================================================================
// BUZZER STATE MACHINE
// ============================================================================

enum BuzzerState {
    BUZZER_IDLE,
    BUZZER_ALARMING,
    BUZZER_SILENCED
};

// Global state variables
extern BuzzerState buzzerState;
extern unsigned long buzzerDuration;

// Buzzer configuration (in milliseconds)
#define BUZZER_PIN 3
#define BUZZ_PHASE_1_ON 200      // First "wup"
#define BUZZ_PHASE_2_OFF 150     // Short pause
#define BUZZ_PHASE_3_ON 200      // Second "wup"
#define BUZZ_PHASE_4_OFF 400     // Long pause (breath room)

// ============================================================================
// BUZZER FUNCTION DECLARATIONS
// ============================================================================

/**
 * Initialize buzzer GPIO pin
 * Call this in setup()
 */
void initBuzzer();

/**
 * Start alarm sequence with engaging pause pattern
 * Pattern: 200ms ON - 150ms OFF - 200ms ON - 400ms OFF (repeat)
 */
void startAlarmSequence();

/**
 * Handle buzzer alarm timing and pattern
 * Call this every loop iteration when alarm is active
 */
void handleBuzzerAlarm();

/**
 * Stop alarm immediately
 * Turns off buzzer and resets state
 */
void stopAlarm();

/**
 * Mute buzzer temporarily (for manual silencing)
 * Alarm state continues but buzzer is silent
 */
void muteBuzzer();

/**
 * Unmute buzzer
 */
void unmuteBuzzer();

#endif // BUZZER_H