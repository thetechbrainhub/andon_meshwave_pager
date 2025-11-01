#ifndef SERIAL_H
#define SERIAL_H

#include <Arduino.h>

// ============================================================================
// SERIAL CONFIGURATION
// ============================================================================

#define RX_PIN 44
#define TX_PIN 43
#define CHAR_TIMEOUT 5000  // ms - timeout for complete message

// Global serial interface
extern HardwareSerial SerialExt;

// Message buffer
extern std::string receivedChars;
extern unsigned long lastCharTime;

// ============================================================================
// SERIAL FUNCTION DECLARATIONS
// ============================================================================

/**
 * Initialize SerialExt (UART1)
 * Call this in setup()
 */
void initSerialExt();

/**
 * Handle incoming serial data from UART1 and Serial
 * Buffers characters and triggers message processing on newline or }
 * Call this every loop iteration
 */
void handleSerialExtInput();

/**
 * Process complete JSON message
 * Detects config commands (no magic word needed)
 * Detects normal messages (requires magic word)
 * Called internally by handleSerialExtInput()
 */
void processReceivedJSON();

#endif // SERIAL_H