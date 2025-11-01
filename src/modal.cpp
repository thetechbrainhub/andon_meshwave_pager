#include "modal.h"
#include <cstring>

// ============================================================================
// GLOBAL INSTANCE
// ============================================================================

Modal modal = {"", "", "", MODAL_HIDDEN, 0, 3000, 0};

// ============================================================================
// MODAL FUNCTIONS
// ============================================================================

void showModal(const char* title, const char* message, const char* detail, uint16_t duration) {
    strncpy(modal.title, title, 31);
    strncpy(modal.message, message, 31);
    strncpy(modal.detail, detail, 31);
    modal.title[31] = '\0';
    modal.message[31] = '\0';
    modal.detail[31] = '\0';
    
    modal.state = MODAL_SHOWING;
    modal.showTime = millis();
    modal.duration = duration;
    modal.opacity = 0;
    
    Serial.printf("🔔 MODAL: %s | %s | %s\n", title, message, detail);
}

void hideModal() {
    modal.state = MODAL_CLOSING;
    modal.showTime = millis();
    modal.opacity = 255;
}

void updateModalState() {
    if (modal.state == MODAL_HIDDEN) return;
    
    unsigned long now = millis();
    unsigned long elapsed = now - modal.showTime;
    
    if (modal.state == MODAL_SHOWING) {
        // Fade in phase (200ms)
        if (elapsed < 200) {
            modal.opacity = (elapsed * 255) / 200;
        } else {
            modal.opacity = 255;
            
            // Auto-close after duration
            if (elapsed > modal.duration) {
                hideModal();
            }
        }
    } 
    else if (modal.state == MODAL_CLOSING) {
        // Fade out phase (200ms)
        if (elapsed < 200) {
            modal.opacity = 255 - ((elapsed * 255) / 200);
        } else {
            modal.state = MODAL_HIDDEN;
            modal.opacity = 0;
        }
    }
}

void drawModal() {
    if (modal.state == MODAL_HIDDEN) return;
    
    // Semi-transparent dark overlay
    display.setDrawColor(0);
    display.drawBox(0, 0, 128, 64);
    display.setDrawColor(1);
    
    // Dialog box dimensions
    int boxWidth = 100;
    int boxHeight = 42;
    int boxX = (128 - boxWidth) / 2;
    int boxY = (64 - boxHeight) / 2;
    
    // Outer border (white)
    display.drawBox(boxX, boxY, boxWidth, boxHeight);
    
    // Inner background (black)
    display.setDrawColor(0);
    display.drawBox(boxX + 1, boxY + 1, boxWidth - 2, boxHeight - 2);
    display.setDrawColor(1);
    
    // Title
    display.setFont(u8g2_font_6x10_tf);
    int titleWidth = display.getStrWidth(modal.title);
    int titleX = boxX + (boxWidth - titleWidth) / 2;
    display.drawStr(titleX, boxY + 10, modal.title);
    
    // Separator line under title
    display.drawLine(boxX + 2, boxY + 12, boxX + boxWidth - 2, boxY + 12);
    
    // Message text
    display.setFont(u8g2_font_5x7_tf);
    int msgWidth = display.getStrWidth(modal.message);
    int msgX = boxX + (boxWidth - msgWidth) / 2;
    display.drawStr(msgX, boxY + 23, modal.message);
    
    // Detail text (value)
    display.setFont(u8g2_font_tom_thumb_4x6_tf);
    int detailWidth = display.getStrWidth(modal.detail);
    int detailX = boxX + (boxWidth - detailWidth) / 2;
    display.drawStr(detailX, boxY + 33, modal.detail);
    
    // Loading spinner (4 phases)
    unsigned long elapsed = millis() - modal.showTime;
    int spinnerPhase = (elapsed / 200) % 4;
    
    int spinnerX = boxX + boxWidth - 8;
    int spinnerY = boxY + 5;
    
    const char spinners[] = {'|', '/', '-', '\\'};
    char spinnerChar[2] = {spinners[spinnerPhase], '\0'};
    display.drawStr(spinnerX, spinnerY, spinnerChar);
}