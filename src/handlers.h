#ifndef HANDLERS_H
#define HANDLERS_H

#include <Arduino.h>

// ============================================================================
// CONFIG HANDLER DECLARATIONS
// ============================================================================

/**
 * Handle configuration commands from JSON
 * Processes SET, GET, and STATUS commands
 * Updates config and displays modal feedback
 * 
 * @param jsonStr JSON string containing command
 */
void handleConfigCommand(String jsonStr);

#endif // HANDLERS_H