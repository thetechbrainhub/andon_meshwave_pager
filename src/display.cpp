/*
 * ============================================================================
 * MESHWAVE PAGER - ANDON MESH VISION MOBILE EXTENSION
 * ============================================================================
 * 
 * PROPRIETARY SOFTWARE - ALL RIGHTS RESERVED
 * 
 * Copyright © 2024-2025 NGIS PTE LTD
 * Author: Christian Zeh (info@ng-is.com)
 * 
 * NOTICE: This source code is proprietary and confidential.
 * Unauthorized use, reproduction, or distribution is strictly prohibited.
 * All rights reserved by NGIS PTE LTD.
 * 
 * This file is part of the MeshWave Pager system and may only be used
 * as part of authorized Andon Mesh Vision deployments.
 * 
 * For licensing inquiries, contact: info@ng-is.com
 * ============================================================================
 */
#include "display.h"
#include "messages.h"
#include "modal.h"
#include "buzzer.h"
#include "config.h"
#include <cstdio>

// Forward declarations
extern int uiState;
extern int confirmSelection;

#define STATE_VIEW 0
#define STATE_DELETE_CONFIRM 1
#define STATE_CLEAR_CONFIRM 2

// ============================================================================
// GLOBAL INSTANCES
// ============================================================================

U8G2_SSD1309_128X64_NONAME0_F_SW_I2C display(U8G2_R0, 2, 1, U8X8_PIN_NONE);

unsigned long lastActivityTime = 0;
bool screenActive = true;

// ============================================================================
// DISPLAY FUNCTIONS
// ============================================================================

void initDisplay() {
    display.begin();
    display.setContrast(128);
    display.setDisplayRotation(U8G2_R0);
    display.clearBuffer();
    display.setDrawColor(1);
    display.setFont(u8g2_font_6x10_tf);
    
    display.drawStr(15, 30, "Initializing...");
    display.sendBuffer();
    delay(500);
    
    Serial.println("Display initialized: SSD1309 2.42\" OLED 128x64");
}

void updateDisplay() {
    updateModalState();
    
    unsigned long now = millis();
    
    // Check if we need to activate screensaver
    if (screenActive && (now - lastActivityTime > SCREENSAVER_TIMEOUT)) {
        display.clearBuffer();
        display.sendBuffer();
        display.setPowerSave(1);
        screenActive = false;
        Serial.println("💤 Screensaver: Display off");
        return;
    }
    
    // If display is off and there are messages, keep rendering in background
    // (don't return here - continue to render content below)
    if (!screenActive && messageCount == 0 && modal.state == MODAL_HIDDEN) {
        // Only sleep if truly nothing to show
        return;
    }
    
    // Wake display if it was off
    if (!screenActive) {
        display.setPowerSave(0);  // Wake from power save
        screenActive = true;
        lastActivityTime = now;
        Serial.println("👀 Display woken from screensaver");
    }
    
    display.clearBuffer();
    display.setDrawColor(1);
    
    if (messageCount == 0 || currentIndex < 0) {
        // Welcome screen
        display.setFont(u8g2_font_6x10_tf);
        int textWidth = display.getStrWidth("Welcome to MeshWave");
        int x = (128 - textWidth) / 2;
        display.drawStr(x, 30, "Welcome to MeshWave");
        
        display.drawLine(0, 48, 128, 48);
        display.setFont(u8g2_font_tom_thumb_4x6_tf);
        int footerWidth = display.getStrWidth("NGIS PTE LTD - MeshWave Pager");
        int footerX = (128 - footerWidth) / 2;
        display.drawStr(footerX, 62, "NGIS PTE LTD - MeshWave Pager");
        
        display.sendBuffer();
        
        if (modal.state != MODAL_HIDDEN) {
            drawModal();
            display.sendBuffer();
        }
        return;
    }
    
    // ===== HEADER ROW: Index and status =====
    display.setFont(u8g2_font_5x7_tf);
    char indexStr[16];
    sprintf(indexStr, "[%d/%d]", currentIndex + 1, messageCount);
    display.drawStr(2, 8, indexStr);
    
    // Display Magic Word on the right
    int magicWordWidth = display.getStrWidth(config.magic_word);
    display.drawStr(128 - magicWordWidth - 2, 8, config.magic_word);
    
    if (buzzerState == BUZZER_ALARMING) {
        display.drawStr(115, 8, "RING");
    }
    
    display.drawLine(0, 10, 128, 10);
    
    // ===== MESSAGE CONTENT =====
    String currentMsg = getMessage(currentIndex);
    
    // Auto-scaling font based on message length
    display.setFont(u8g2_font_6x10_tf);
    int charsPerLine_large = 22;
    int lineHeight_large = 11;
    int linesNeeded_large = 0;
    int pos = 0;
    
    // Count lines needed with large font
    while (pos < currentMsg.length()) {
        int end = pos + charsPerLine_large;
        if (end > currentMsg.length()) {
            end = currentMsg.length();
        }
        
        if (end < currentMsg.length() && currentMsg[end] != ' ') {
            int lastSpace = currentMsg.lastIndexOf(' ', end - 1);
            if (lastSpace > pos && lastSpace > pos + 10) {
                end = lastSpace;
            }
        }
        
        linesNeeded_large++;
        pos = end;
        while (pos < currentMsg.length() && currentMsg[pos] == ' ') {
            pos++;
        }
    }
    
    // Select font based on message length
    int charsPerLine, lineHeight;
    const uint8_t* selectedFont;
    
    if (linesNeeded_large <= 3) {
        selectedFont = u8g2_font_6x10_tf;
        charsPerLine = 22;
        lineHeight = 11;
    } else if (linesNeeded_large <= 5) {
        selectedFont = u8g2_font_5x7_tf;
        charsPerLine = 26;
        lineHeight = 9;
    } else {
        selectedFont = u8g2_font_tom_thumb_4x6_tf;
        charsPerLine = 32;
        lineHeight = 8;
    }
    
    display.setFont(selectedFont);
    
    int startY = 20;
    pos = 0;
    int line = 0;
    int maxLines = 5;
    
    // Render message lines
    while (pos < currentMsg.length() && line < maxLines) {
        int end = pos + charsPerLine;
        if (end > currentMsg.length()) {
            end = currentMsg.length();
        }
        
        if (end < currentMsg.length() && currentMsg[end] != ' ') {
            int lastSpace = currentMsg.lastIndexOf(' ', end - 1);
            if (lastSpace > pos && lastSpace > pos + 10) {
                end = lastSpace;
            }
        }
        
        String part = currentMsg.substring(pos, end);
        part.trim();
        
        if (part.length() > 0) {
            display.drawStr(2, startY + (line * lineHeight), part.c_str());
            line++;
        }
        
        pos = end;
        while (pos < currentMsg.length() && currentMsg[pos] == ' ') {
            pos++;
        }
    }
    
    // Show ellipsis if text continues
    if (pos < currentMsg.length() && line < maxLines) {
        display.drawStr(2, startY + (line * lineHeight), "...");
    }
    
    // ===== FOOTER =====
    display.setFont(u8g2_font_tom_thumb_4x6_tf);
    int separatorY = startY + (maxLines * lineHeight) + 4;
    display.drawLine(0, separatorY, 128, separatorY);
    display.drawStr(8, separatorY + 14, "1x:Mute  2x:Del  3s:Clear");
    
    // ===== CONFIRMATION DIALOGS =====
    if (uiState == STATE_DELETE_CONFIRM) {
        display.setDrawColor(1);
        display.drawBox(10, 28, 108, 26);
        display.setDrawColor(0);
        display.drawBox(11, 29, 106, 24);
        display.setDrawColor(1);
        
        display.setFont(u8g2_font_6x10_tf);
        display.drawStr(35, 38, "Delete?");
        
        display.setFont(u8g2_font_5x7_tf);
        if (confirmSelection == 0) {
            display.drawStr(25, 51, "> No      Yes");
        } else {
            display.drawStr(25, 51, "  No    > Yes");
        }
    } 
    else if (uiState == STATE_CLEAR_CONFIRM) {
        display.setDrawColor(1);
        display.drawBox(8, 25, 112, 32);
        display.setDrawColor(0);
        display.drawBox(9, 26, 110, 30);
        display.setDrawColor(1);
        
        display.setFont(u8g2_font_6x10_tf);
        display.drawStr(28, 36, "Clear All?");
        
        display.setFont(u8g2_font_5x7_tf);
        if (confirmSelection == 0) {
            display.drawStr(22, 52, "> No      Yes");
        } else {
            display.drawStr(22, 52, "  No    > Yes");
        }
    }
    
    display.sendBuffer();
    
    // Render modal on top if active
    if (modal.state != MODAL_HIDDEN) {
        drawModal();
        display.sendBuffer();
    }
}