#ifndef MODAL_H
#define MODAL_H

#include <Arduino.h>
#include <U8g2lib.h>

// ============================================================================
// MODAL STATE MACHINE
// ============================================================================

enum ModalState {
    MODAL_HIDDEN,
    MODAL_SHOWING,
    MODAL_CLOSING
};

struct Modal {
    char title[32];
    char message[32];
    char detail[32];
    ModalState state;
    unsigned long showTime;
    unsigned long duration;
    uint8_t opacity;
};

// Global modal instance
extern Modal modal;
extern U8G2_SSD1309_128X64_NONAME0_F_SW_I2C display;

// ============================================================================
// MODAL FUNCTION DECLARATIONS
// ============================================================================

/**
 * Show a modal dialog with title, message, and detail
 * 
 * @param title     Short title (e.g., "OK", "ERROR", "INFO")
 * @param message   Main message text
 * @param detail    Detail/value text (e.g., "8000 ms")
 * @param duration  How long to show in milliseconds (default 3000)
 */
void showModal(const char* title, const char* message, const char* detail, uint16_t duration = 3000);

/**
 * Hide modal (starts fade-out animation)
 */
void hideModal();

/**
 * Update modal state (animations, auto-close)
 * Call this every loop iteration
 */
void updateModalState();

/**
 * Draw modal on display
 * Only draws if modal is not hidden
 */
void drawModal();

#endif // MODAL_H