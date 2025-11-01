#include "messages.h"
#include <Preferences.h>

// ============================================================================
// GLOBAL INSTANCES
// ============================================================================

String messages[MAX_MESSAGES];
int messageCount = 0;
int currentIndex = -1;

// Preferences for persistent storage
static Preferences msgPrefs;

// ============================================================================
// MESSAGE FUNCTIONS
// ============================================================================

void loadMessages() {
    msgPrefs.begin("andon-messages", true);
    messageCount = msgPrefs.getInt("count", 0);
    
    for (int i = 0; i < messageCount && i < MAX_MESSAGES; i++) {
        String key = MESSAGE_KEY_PREFIX;
        key += i;
        messages[i] = msgPrefs.getString(key.c_str(), "");
    }
    
    msgPrefs.end();
    
    currentIndex = -1;
    
    Serial.printf("Loaded %d messages from storage (no auto-display)\n", messageCount);
}

void addMessage(const String& msg) {
    if (messageCount < MAX_MESSAGES) {
        messages[messageCount] = msg;
        messageCount++;
    } else {
        // Storage full - shift all messages down, remove oldest
        for (int i = 0; i < MAX_MESSAGES - 1; i++) {
            messages[i] = messages[i + 1];
        }
        messages[MAX_MESSAGES - 1] = msg;
    }
    
    // Save to persistent storage
    msgPrefs.begin("andon-messages", false);
    for (int i = 0; i < messageCount && i < MAX_MESSAGES; i++) {
        String key = MESSAGE_KEY_PREFIX;
        key += i;
        msgPrefs.putString(key.c_str(), messages[i].c_str());
    }
    msgPrefs.putInt("count", messageCount);
    msgPrefs.end();
    
    // Set current index to newest message
    currentIndex = messageCount - 1;
    
    Serial.printf("Message added. Total: %d\n", messageCount);
}

void deleteMessage(int index) {
    if (index < 0 || index >= messageCount) {
        return;
    }
    
    // Shift messages down from deleted index
    for (int i = index; i < messageCount - 1; i++) {
        messages[i] = messages[i + 1];
    }
    messageCount--;
    
    // Save to persistent storage
    msgPrefs.begin("andon-messages", false);
    for (int i = 0; i < messageCount && i < MAX_MESSAGES; i++) {
        String key = MESSAGE_KEY_PREFIX;
        key += i;
        msgPrefs.putString(key.c_str(), messages[i].c_str());
    }
    msgPrefs.putInt("count", messageCount);
    msgPrefs.end();
    
    // Adjust current index
    if (messageCount == 0) {
        currentIndex = -1;
    } else if (currentIndex >= messageCount) {
        currentIndex = messageCount - 1;
    }
    
    Serial.printf("Message deleted. Total: %d\n", messageCount);
}

void clearAllMessages() {
    messageCount = 0;
    currentIndex = -1;
    
    msgPrefs.begin("andon-messages", false);
    msgPrefs.clear();
    msgPrefs.end();
    
    Serial.println("All messages cleared");
}

int getMessageCount() {
    return messageCount;
}

String getMessage(int index) {
    if (index < 0 || index >= messageCount) {
        return "";
    }
    return messages[index];
}

void nextMessage() {
    if (messageCount == 0) {
        currentIndex = -1;
        return;
    }
    
    if (currentIndex < 0) {
        currentIndex = messageCount - 1;
    } else if (currentIndex < messageCount - 1) {
        currentIndex++;
    } else {
        currentIndex = 0;  // Wrap around
    }
}

void previousMessage() {
    if (messageCount == 0) {
        currentIndex = -1;
        return;
    }
    
    if (currentIndex < 0) {
        currentIndex = 0;
    } else if (currentIndex > 0) {
        currentIndex--;
    } else {
        currentIndex = messageCount - 1;  // Wrap around
    }
}