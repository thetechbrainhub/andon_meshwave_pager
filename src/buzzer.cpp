#include "buzzer.h"

// ============================================================================
// GLOBAL STATE VARIABLES
// ============================================================================

BuzzerState buzzerState = BUZZER_IDLE;
unsigned long buzzerDuration = 5000;
unsigned long buzzerStartTime = 0;
unsigned long lastBuzzerToggle = 0;
int buzzerPhase = 0;
bool buzzerMuted = false;

// ============================================================================
// BUZZER FUNCTIONS
// ============================================================================

void initBuzzer() {
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);
    gpio_set_drive_capability((gpio_num_t)BUZZER_PIN, GPIO_DRIVE_CAP_3);
    Serial.printf("Buzzer initialized on GPIO %d\n", BUZZER_PIN);
}

void startAlarmSequence() {
    Serial.println("🚨 ALARM: New message received! Starting alarm sequence...");
    buzzerState = BUZZER_ALARMING;
    buzzerStartTime = millis();
    lastBuzzerToggle = millis();
    buzzerPhase = 0;
    buzzerMuted = false;
    
    if (!buzzerMuted) {
        digitalWrite(BUZZER_PIN, HIGH);  // Start with first "wup"
    }
}

void handleBuzzerAlarm() {
    unsigned long now = millis();
    unsigned long elapsedTime = now - buzzerStartTime;
    
    // Stop alarm after buzzer_duration
    if (elapsedTime > buzzerDuration) {
        stopAlarm();
        return;
    }
    
    // Only process if not muted
    if (buzzerMuted) {
        return;
    }
    
    unsigned long timeSinceLastToggle = now - lastBuzzerToggle;
    
    // Pause pattern: 200ms ON - 150ms OFF - 200ms ON - 400ms OFF (repeat)
    switch(buzzerPhase) {
        case 0:  // Phase 1: 200ms ON (first "wup")
            if (timeSinceLastToggle >= BUZZ_PHASE_1_ON) {
                digitalWrite(BUZZER_PIN, LOW);  // Turn off
                buzzerPhase = 1;
                lastBuzzerToggle = now;
            }
            break;
            
        case 1:  // Phase 2: 150ms OFF (short pause)
            if (timeSinceLastToggle >= BUZZ_PHASE_2_OFF) {
                digitalWrite(BUZZER_PIN, HIGH);  // Turn on
                buzzerPhase = 2;
                lastBuzzerToggle = now;
            }
            break;
            
        case 2:  // Phase 3: 200ms ON (second "wup")
            if (timeSinceLastToggle >= BUZZ_PHASE_3_ON) {
                digitalWrite(BUZZER_PIN, LOW);  // Turn off
                buzzerPhase = 3;
                lastBuzzerToggle = now;
            }
            break;
            
        case 3:  // Phase 4: 400ms OFF (long pause - breath room)
            if (timeSinceLastToggle >= BUZZ_PHASE_4_OFF) {
                digitalWrite(BUZZER_PIN, HIGH);  // Turn on again
                buzzerPhase = 0;  // Back to phase 1, pattern repeats
                lastBuzzerToggle = now;
            }
            break;
    }
}

void stopAlarm() {
    digitalWrite(BUZZER_PIN, LOW);
    buzzerState = BUZZER_SILENCED;
    buzzerPhase = 0;
    buzzerMuted = false;
    Serial.println("Alarm stopped.");
}

void muteBuzzer() {
    if (buzzerState == BUZZER_ALARMING) {
        digitalWrite(BUZZER_PIN, LOW);
        buzzerMuted = true;
        Serial.println("🔇 Buzzer muted temporarily");
    }
}

void unmuteBuzzer() {
    buzzerMuted = false;
    Serial.println("🔊 Buzzer unmuted");
}