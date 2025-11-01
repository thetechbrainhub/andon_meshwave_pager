#include "encoder.h"
#include "messages.h"
#include "display.h"
#include <Adafruit_MCP23X17.h>

// Forward declarations for functions in main.cpp
extern void updateDisplay();
extern void muteBuzzer();
extern void startAlarmSequence();
extern unsigned long lastActivityTime;
extern bool screenActive;
extern int uiState;
extern int confirmSelection;
extern Adafruit_MCP23X17 mcp;

#define STATE_VIEW 0
#define STATE_DELETE_CONFIRM 1
#define STATE_CLEAR_CONFIRM 2

// ============================================================================
// GLOBAL INSTANCES
// ============================================================================

EncoderState encoderState = {3, 0, 0};

// Button state variables
static int lastSW = 1;
static unsigned long swPressTime = 0;
static int clickCount = 0;
static unsigned long lastClickTime = 0;
static bool longPressHandled = false;

// ============================================================================
// GREY CODE STATE MACHINE
// ============================================================================

// Grey Code mapping for valid transitions
// States: 00=0, 01=1, 11=2, 10=3
const int greyCodeTable[4][4] = {
    {0, 3, 1, 0},   // from State 0 (00)
    {2, 1, 0, 2},   // from State 1 (01)
    {3, 0, 2, 3},   // from State 2 (11)
    {1, 2, 3, 1}    // from State 3 (10)
};

// ============================================================================
// ENCODER FUNCTIONS
// ============================================================================

void initEncoder() {
    mcp.pinMode(ENCODER_CLK_PIN, INPUT_PULLUP);
    mcp.pinMode(ENCODER_DT_PIN, INPUT_PULLUP);
    mcp.pinMode(ENCODER_SW_PIN, INPUT_PULLUP);
    
    encoderState.prevState = 3;
    encoderState.lastChangeTime = millis();
    
    Serial.println("Rotary Encoder initialized with Grey Code State Machine");
}

void handleRotaryEncoder() {
    unsigned long now = millis();
    
    // Screensaver wakeup: encoder activity wakes display
    if (!screenActive) {
        int clk = mcp.digitalRead(ENCODER_CLK_PIN);
        int dt = mcp.digitalRead(ENCODER_DT_PIN);
        int currentState = (clk << 1) | dt;
        
        if (currentState != encoderState.prevState) {
            Serial.println("⏰ Wakeup: Encoder activity detected");
            lastActivityTime = now;
            screenActive = true;
            display.setPowerSave(0);  // Wake display from power save
            updateDisplay();
            encoderState.prevState = currentState;
        }
        return;
    }
    
    // In confirmation dialogs: use rotation for Yes/No selection
    if (uiState == STATE_DELETE_CONFIRM || uiState == STATE_CLEAR_CONFIRM) {
        handleConfirmationDialogRotation();
    } else {
        // Normal mode: rotation navigates messages
        handleEncoderRotation();
    }
    
    handleEncoderButton();
}

void handleEncoderRotation() {
    unsigned long now = millis();
    
    if (messageCount == 0) return;
    
    // Skip if in confirmation dialog
    if (uiState == STATE_DELETE_CONFIRM || uiState == STATE_CLEAR_CONFIRM) {
        return;
    }
    
    int clk = mcp.digitalRead(ENCODER_CLK_PIN);
    int dt = mcp.digitalRead(ENCODER_DT_PIN);
    int currentState = (clk << 1) | dt;
    
    if (currentState != encoderState.prevState && 
        (now - encoderState.lastChangeTime) > STATE_DEBOUNCE) {
        
        encoderState.lastChangeTime = now;
        int prevState = encoderState.prevState;
        bool isCW = false;
        bool validTransition = false;
        
        // Detect clockwise rotation (CW)
        if ((prevState == 3 && currentState == 1) ||
            (prevState == 1 && currentState == 0) ||
            (prevState == 0 && currentState == 2) ||
            (prevState == 2 && currentState == 3)) {
            isCW = true;
            validTransition = true;
        } 
        // Detect counter-clockwise rotation (CCW)
        else if ((prevState == 3 && currentState == 2) ||
                 (prevState == 2 && currentState == 0) ||
                 (prevState == 0 && currentState == 1) ||
                 (prevState == 1 && currentState == 3)) {
            isCW = false;
            validTransition = true;
        }
        
        if (validTransition) {
            lastActivityTime = now;
            
            encoderState.stepsDetected++;
            
            // Detect full step (2 half-steps)
            if (encoderState.stepsDetected >= 2) {
                if (isCW) {
                    nextMessage();
                } else {
                    previousMessage();
                }
                updateDisplay();
                encoderState.stepsDetected = 0;
            }
        }
        
        encoderState.prevState = currentState;
    }
}

void handleConfirmationDialogRotation() {
    unsigned long now = millis();
    
    int clk = mcp.digitalRead(ENCODER_CLK_PIN);
    int dt = mcp.digitalRead(ENCODER_DT_PIN);
    int currentState = (clk << 1) | dt;
    
    if (currentState != encoderState.prevState && 
        (now - encoderState.lastChangeTime) > STATE_DEBOUNCE) {
        
        encoderState.lastChangeTime = now;
        int prevState = encoderState.prevState;
        
        bool isCW = false;
        bool validTransition = false;
        
        // CW = Yes, CCW = No
        if ((prevState == 3 && currentState == 1) ||
            (prevState == 1 && currentState == 0) ||
            (prevState == 0 && currentState == 2) ||
            (prevState == 2 && currentState == 3)) {
            isCW = true;
            validTransition = true;
        } else if ((prevState == 3 && currentState == 2) ||
                   (prevState == 2 && currentState == 0) ||
                   (prevState == 0 && currentState == 1) ||
                   (prevState == 1 && currentState == 3)) {
            isCW = false;
            validTransition = true;
        }
        
        if (validTransition) {
            confirmSelection = isCW ? 1 : 0;  // CW=Yes(1), CCW=No(0)
            Serial.printf("Dialog Selection: %s\n", confirmSelection == 1 ? "YES" : "NO");
            updateDisplay();
        }
        
        encoderState.prevState = currentState;
    }
}

void handleEncoderButton() {
    unsigned long now = millis();
    int sw = mcp.digitalRead(ENCODER_SW_PIN);
    
    // Screensaver wakeup: button press wakes display
    if (!screenActive && sw == 0) {
        Serial.println("⏰ Wakeup: Button press detected");
        lastActivityTime = now;
        screenActive = true;
        display.setPowerSave(0);  // Wake display from power save
        updateDisplay();
        lastSW = sw;
        return;
    }
    
    if (!screenActive) {
        lastSW = sw;
        return;
    }
    
    // Button pressed (transition from HIGH to LOW)
    if (sw == 0 && lastSW == 1) {
        lastActivityTime = now;
        
        // Reset click counter if timeout exceeded
        if (clickCount > 0 && (now - lastClickTime) > CLICK_TIMEOUT) {
            clickCount = 0;
        }
        
        swPressTime = now;
        clickCount++;
        lastClickTime = now;
        longPressHandled = false;
        
        Serial.printf("Button PRESSED - Click count: %d at %lu ms\n", clickCount, now);
    }
    
    // Button held down - check for long press
    if (sw == 0 && lastSW == 0) {
        unsigned long pressDuration = now - swPressTime;
        
        // Long press detected (3 seconds) - only in VIEW state
        if (pressDuration >= LONG_PRESS_DURATION && !longPressHandled && clickCount == 1) {
            if (uiState == STATE_VIEW && messageCount > 0) {
                Serial.println("⏱️ LONG PRESS (3 sec) - Starting CLEAR_CONFIRM dialog");
                longPressHandled = true;
                clickCount = 0;
                uiState = STATE_CLEAR_CONFIRM;
                confirmSelection = 0;
                updateDisplay();
            }
        }
    }
    
    // Button released (transition from LOW to HIGH)
    if (sw == 1 && lastSW == 0) {
        unsigned long pressDuration = now - swPressTime;
        
        Serial.printf("Button RELEASED after %lu ms - clickCount: %d\n", pressDuration, clickCount);
        
        // If long press already handled, don't process short press
        if (longPressHandled) {
            Serial.println("Long-press already handled");
            lastSW = sw;
            return;
        }
        
        // Short press (less than long press duration)
        if (pressDuration < LONG_PRESS_DURATION) {
            
            // In confirmation dialogs: click executes selection
            if (uiState == STATE_DELETE_CONFIRM || uiState == STATE_CLEAR_CONFIRM) {
                if (clickCount == 1) {
                    Serial.println("✓ CLICK in Dialog - Executing selection");
                    
                    if (uiState == STATE_DELETE_CONFIRM && confirmSelection == 1) {
                        deleteMessage(currentIndex);
                        Serial.printf("Message deleted. Remaining: %d\n", messageCount);
                    } else if (uiState == STATE_CLEAR_CONFIRM && confirmSelection == 1) {
                        clearAllMessages();
                        Serial.println("All messages cleared");
                    }
                    
                    uiState = STATE_VIEW;
                    clickCount = 0;
                    updateDisplay();
                }
            } 
            // In view mode: multiple clicks for different actions
            else {
                if (clickCount == 1) {
                    Serial.println("1 CLICK - Muting alarm/buzzer temporarily");
                    muteBuzzer();
                }
                else if (clickCount == 2) {
                    if ((now - lastClickTime) < CLICK_TIMEOUT) {
                        Serial.println("👆 DOUBLE CLICK - Starting DELETE_CONFIRM dialog");
                        uiState = STATE_DELETE_CONFIRM;
                        confirmSelection = 0;
                        clickCount = 0;
                        updateDisplay();
                    }
                }
            }
        }
    }
    
    lastSW = sw;
}