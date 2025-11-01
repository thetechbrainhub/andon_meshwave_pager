#ifndef MESSAGES_H
#define MESSAGES_H

#include <Arduino.h>

// ============================================================================
// MESSAGE STORAGE CONFIGURATION
// ============================================================================

#define MAX_MESSAGES 50
#define MESSAGE_KEY_PREFIX "msg_"

// Global state variables
extern String messages[MAX_MESSAGES];
extern int messageCount;
extern int currentIndex;

// ============================================================================
// MESSAGE FUNCTION DECLARATIONS
// ============================================================================

/**
 * Load all messages from persistent storage (NVS)
 * Call this in setup()
 */
void loadMessages();

/**
 * Add a new message to storage
 * If storage is full, removes oldest message
 * 
 * @param msg Message text to add
 */
void addMessage(const String& msg);

/**
 * Delete a message by index
 * Shifts remaining messages down
 * 
 * @param index Index of message to delete
 */
void deleteMessage(int index);

/**
 * Delete all messages
 * Clears storage and resets indices
 */
void clearAllMessages();

/**
 * Get current message count
 * 
 * @return Number of messages stored
 */
int getMessageCount();

/**
 * Get message by index
 * 
 * @param index Message index
 * @return Message string at index
 */
String getMessage(int index);

/**
 * Navigate to next message
 * Wraps around to beginning
 */
void nextMessage();

/**
 * Navigate to previous message
 * Wraps around to end
 */
void previousMessage();

#endif // MESSAGES_H