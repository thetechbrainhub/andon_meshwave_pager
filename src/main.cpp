/*
 * Andon System with MCP23017 I2C GPIO Expander + Triple-Press Override
 * Platform: XIAO ESP32S3
 * 
 * Copyright (c) 2025 Christian Zeh. All rights reserved.
 * Contact: thetechbrainhub@gmail.com
 * 
 * PROPRIETARY AND CONFIDENTIAL
 * 
 * This software is the proprietary information of Christian Zeh.
 * Use, disclosure, reproduction, or distribution of this software, in whole
 * or in part, is strictly prohibited without the prior written consent of
 * the copyright owner.
 * 
 * This software is provided "AS IS" without warranty of any kind, express
 * or implied, including but not limited to the warranties of merchantability,
 * fitness for a particular purpose, and non-infringement. In no event shall
 * the copyright owner be liable for any claim, damages, or other liability,
 * whether in an action of contract, tort, or otherwise, arising from, out of,
 * or in connection with this software or the use or other dealings in this software.
 * 
 * Unauthorized copying, modification, distribution, or use of this software
 * is a violation of applicable laws and may result in severe civil and
 * criminal penalties.
 * 
 * For licensing inquiries, contact: thetechbrainhub@gmail.com
 * 
 * DESCRIPTION:
 * Industrial Andon system with 5 buttons and LEDs for production monitoring.
 * 3 buttons/LEDs connected directly to ESP32S3, 2 additional via MCP23017 I2C expander.
 * Features BLE configuration, serial JSON output, configurable press duration, and
 * triple-press override for manual OFF switching after power failures.
 * 
 * FUNCTIONALITY:
 * - Short press (< pressDuration): Turn OFF (problem solved)
 * - Long press (> pressDuration): Turn ON (activate alarm)
 * - Triple-press override: 3 quick presses (each <300ms, max 500ms apart) force OFF
 * - BLE configuration: Set pressDuration (1-30 seconds) for all buttons
 * - JSON output: {"P1":"ON"}, {"P2":"OFF"}, etc. via serial interface
 * - Debouncing: 50ms for all buttons to prevent contact bounce
 * 
 * TRIPLE-PRESS OVERRIDE:
 * - 3 presses within 2 seconds total
 * - Each press must be < 300ms duration
 * - Max 500ms pause between presses
 * - Forces button state to OFF immediately
 * - Confirmation: 3x LED blink (150ms on/off)
 * - Applies to all 5 buttons individually
 * - Counter resets on timeout, long press, or long pause
 * 
 * HARDWARE WIRING:
 * 
 * XIAO ESP32S3 <-> MCP23017 Breakout:
 * 3.3V    <-> VDD
 * GND     <-> VSS/GND
 * GPIO5   <-> SDA
 * GPIO6   <-> SCL
 * 
 * MCP23017 Address Pins:
 * A0 <-> GND
 * A1 <-> GND
 * A2 <-> GND
 * (for I2C address 0x20)
 * 
 * ESP32S3 BUTTONS/LEDS:
 * Green:  Button=GPIO3, LED=GPIO4  (⚠️ GPIO3 = JTAG Pin!)
 * Orange: Button=GPIO2, LED=GPIO1
 * Red:    Button=GPIO7, LED=GPIO8
 * 
 * MCP23017 BUTTONS/LEDS:
 * Blue:   Button=Pin14(B6), LED=Pin13(B5)
 * White:  Button=Pin12(B4), LED=Pin11(B3)
 * 
 * LED WIRING (identical for ESP32S3 and MCP23017):
 * LED Anode (+) <-> GPIO/MCP Pin
 * LED Cathode (-) <-> 330Ω Resistor <-> GND
 * Logic: HIGH = LED ON, LOW = LED OFF
 * 
 * BUTTON WIRING:
 * One end <-> GPIO/MCP Pin
 * Other end <-> GND
 * Internal pull-up enabled: HIGH = not pressed, LOW = pressed
 * 
 * SERIAL COMMUNICATION:
 * TX: GPIO43, RX: GPIO44 (115200 baud)
 * Outputs JSON messages for external systems
 * 
 * BLE CONFIGURATION:
 * Device name: "AndonXXXXXX" (with MAC address)
 * PIN: "123456"
 * Characteristic: Send pressDuration value (1000-30000ms)
 * 
 * PIN MAPPING MCP23017 (Adafruit Library):
 * A0=0, A1=1, A2=2, A3=3, A4=4, A5=5, A6=6, A7=7
 * B0=8, B1=9, B2=10, B3=11, B4=12, B5=13, B6=14, B7=15
 */

#include <Arduino.h>
#include <HardwareSerial.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <BLESecurity.h>
#include <Preferences.h>
#include <Wire.h>
#include <Adafruit_MCP23X17.h>

// UUIDs for the service and characteristic
#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

// GPIO pins for ESP32S3 buttons (button + LED)
#define BTN1_PIN 3  // Green Button (JTAG Pin - intentional!)
#define LED1_PIN 4  // Green LED
#define BTN2_PIN 2  // Orange Button
#define LED2_PIN 1  // Orange LED
#define BTN3_PIN 7  // Red Button
#define LED3_PIN 8  // Red LED

// I2C pins for MCP23017
#define SDA_PIN 5   // I2C SDA
#define SCL_PIN 6   // I2C SCL

// MCP23017 pins for additional buttons
#define MCP_BTN4_PIN 14  // Blue Button (B6)
#define MCP_LED4_PIN 13  // Blue LED (B5)
#define MCP_BTN5_PIN 12  // White Button (B4)
#define MCP_LED5_PIN 11  // White LED (B3)

// Define additional serial pins for XIAO ESP32 S3
#define RX_PIN 44   // RX2 Pin
#define TX_PIN 43   // TX2 Pin

// PIN for BLE authentication
#define BLE_PIN "123456"  // 6-digit PIN code

// Triple-press parameters
#define TRIPLE_PRESS_MAX_DURATION 300      // Max duration per press (ms)
#define TRIPLE_PRESS_MAX_PAUSE 500         // Max pause between presses (ms)
#define TRIPLE_PRESS_TOTAL_TIMEOUT 2000    // Total timeout for sequence (ms)
#define TRIPLE_PRESS_BLINK_INTERVAL 150    // Blink interval for confirmation (ms)

// Initialize second serial interface
HardwareSerial SerialExt(1); // Use UART1

// Initialize MCP23017
Adafruit_MCP23X17 mcp;

// Debounce time in milliseconds
#define DEBOUNCE_DELAY 50

// Blink parameters
#define BLINK_COUNT 3
#define BLINK_DELAY 200

// Global variables
uint32_t pressDuration = 5000; // Default value: 5 seconds (configurable via BLE)
Preferences preferences;
BLEServer* pServer = NULL;
BLECharacteristic* pressDurationCharacteristic = NULL;
bool deviceConnected = false;

// Global variable to collect received characters
std::string receivedChars = "";
unsigned long lastCharTime = 0;
#define CHAR_TIMEOUT 2000 // 2 seconds timeout for automatic processing

// Structure for triple-press detection
struct TriplePressState {
    uint8_t count;                    // Number of presses detected (0-3)
    unsigned long firstPressTime;    // Time of first press in sequence
    unsigned long lastReleaseTime;   // Time of last button release
    bool isActive;                   // True if sequence is active
};

// Structure for buttons
struct Button {
    uint8_t btnPin;
    uint8_t ledPin;
    bool isPressed;
    bool lastState;
    unsigned long pressTime;
    unsigned long lastDebounceTime;
    bool isOn; // Stores the current state (ON or OFF)
    bool isMCP; // True if button/LED is on MCP23017
    const char* name; // Name for debugging
    TriplePressState triplePress; // Triple-press state
};

Button buttons[] = {
    {BTN1_PIN, LED1_PIN, false, false, 0, 0, false, false, "Green", {0, 0, 0, false}},   // P1
    {BTN2_PIN, LED2_PIN, false, false, 0, 0, false, false, "Orange", {0, 0, 0, false}},  // P2
    {BTN3_PIN, LED3_PIN, false, false, 0, 0, false, false, "Red", {0, 0, 0, false}},     // P3
    {MCP_BTN4_PIN, MCP_LED4_PIN, false, false, 0, 0, false, true, "Blue", {0, 0, 0, false}},   // P4
    {MCP_BTN5_PIN, MCP_LED5_PIN, false, false, 0, 0, false, true, "White", {0, 0, 0, false}}   // P5
};

const int BUTTON_COUNT = sizeof(buttons) / sizeof(buttons[0]);

// Function to generate a unique device name with MAC address
String getUniqueDeviceName() {
    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_BT);
    char deviceName[20];
    sprintf(deviceName, "Andon%02X%02X%02X", mac[3], mac[4], mac[5]);
    return String(deviceName);
}

// Function to process collected characters
void processReceivedValue() {
    if (receivedChars.length() > 0) {
        // Convert the string to a value
        uint32_t newDuration = strtoul(receivedChars.c_str(), NULL, 10);
        
        // Validate the value
        if (newDuration >= 1000 && newDuration <= 30000) {
            pressDuration = newDuration;
            
            // Store value permanently
            preferences.begin("button-config", false);
            preferences.putUInt("duration", pressDuration);
            preferences.end();
            
            Serial.printf("New pressDuration: %d ms (applies to all 5 buttons)\n", pressDuration);
        } else {
            Serial.printf("Invalid value for pressDuration: %d ms (must be between 1000-30000)\n", newDuration);
        }
        
        // Clear the buffer for the next input
        receivedChars = "";
    }
}

// Callback for BLE connections
class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
      deviceConnected = true;
      Serial.println("BLE device connected");
    }

    void onDisconnect(BLEServer* pServer) {
      deviceConnected = false;
      Serial.println("BLE device disconnected");
      // After disconnection, immediately start advertising again
      BLEDevice::startAdvertising();
      Serial.println("Advertising restarted");
      
      // Process pending inputs upon disconnection
      if (receivedChars.length() > 0) {
          processReceivedValue();
      }
    }
};

// Callback for authentication
class MySecurity : public BLESecurityCallbacks {
    uint32_t onPassKeyRequest() {
        Serial.println("BLE: PassKey Request");
        return atoi(BLE_PIN);
    }

    void onPassKeyNotify(uint32_t pass_key) {
        Serial.printf("BLE: PassKey Notify - %06d\n", pass_key);
    }

    bool onConfirmPIN(uint32_t pass_key) {
        Serial.printf("BLE: Confirming PIN %06d\n", pass_key);
        return pass_key == atoi(BLE_PIN);
    }

    bool onSecurityRequest() {
        Serial.println("BLE: Security Request");
        return true;
    }

    void onAuthenticationComplete(esp_ble_auth_cmpl_t auth_complete) {
        if (auth_complete.success) {
            Serial.println("BLE: Authentication Success");
        } else {
            Serial.printf("BLE: Authentication Failure - %d\n", auth_complete.fail_reason);
        }
    }
};

// Callback for Characteristic changes
class PressDurationCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
      std::string value = pCharacteristic->getValue();
      if (value.length() > 0) {
        // Debug: Print the raw received bytes
        Serial.print("Received raw value: ");
        for (int i = 0; i < value.length(); i++) {
          Serial.printf("%02X ", (uint8_t)value[i]);
        }
        Serial.println();
        
        // Process each received character
        for (int i = 0; i < value.length(); i++) {
          char c = value[i];
          
          // If the character is a digit, add it to the string
          if (c >= '0' && c <= '9') {
            receivedChars += c;
            lastCharTime = millis();
            Serial.printf("Current buffer: %s\n", receivedChars.c_str());
          }
          // If Enter/Return (13/0x0D or 10/0x0A) is received, process the complete string
          else if (c == 13 || c == 10) {
            processReceivedValue();
          }
        }
      }
    }
};

// Function to read button state (ESP32S3 or MCP23017)
bool readButtonState(int buttonIndex) {
    if (buttons[buttonIndex].isMCP) {
        return mcp.digitalRead(buttons[buttonIndex].btnPin) == LOW;
    } else {
        return digitalRead(buttons[buttonIndex].btnPin) == LOW;
    }
}

// Function to update LED states based on button state
void updateLED(int buttonIndex) {
    bool ledState = buttons[buttonIndex].isOn;
    
    if (buttons[buttonIndex].isMCP) {
        // MCP23017 LEDs: Normal logic (HIGH = ON, LOW = OFF)
        mcp.digitalWrite(buttons[buttonIndex].ledPin, ledState ? HIGH : LOW);
    } else {
        // ESP32S3 LEDs: Same logic as MCP (HIGH = ON, LOW = OFF)
        digitalWrite(buttons[buttonIndex].ledPin, ledState ? HIGH : LOW);
    }
}

// Function to send the state via serial interface
void sendState(int buttonIndex) {
    // JSON message: "ON" when LED ON, "OFF" when LED OFF (correct logic)
    const char* stateString = buttons[buttonIndex].isOn ? "ON" : "OFF";
    
    // Send state information to SerialEXT
    SerialExt.printf("{\"P%d\":\"%s\"}\n", buttonIndex + 1, stateString);
    
    // Log the state change to the main Serial port for debugging
    Serial.printf("%s Button P%d state changed to %s\n", 
                  buttons[buttonIndex].name, 
                  buttonIndex + 1, 
                  stateString);
}

// Function to blink LED for confirmation (blocking)
void blinkLEDConfirmation(int buttonIndex) {
    for (int i = 0; i < 3; i++) {
        // Turn LED ON
        if (buttons[buttonIndex].isMCP) {
            mcp.digitalWrite(buttons[buttonIndex].ledPin, HIGH);
        } else {
            digitalWrite(buttons[buttonIndex].ledPin, HIGH);
        }
        delay(TRIPLE_PRESS_BLINK_INTERVAL);
        
        // Turn LED OFF
        if (buttons[buttonIndex].isMCP) {
            mcp.digitalWrite(buttons[buttonIndex].ledPin, LOW);
        } else {
            digitalWrite(buttons[buttonIndex].ledPin, LOW);
        }
        delay(TRIPLE_PRESS_BLINK_INTERVAL);
    }
    
    // Restore original LED state
    updateLED(buttonIndex);
}

// Function to reset triple-press state
void resetTriplePressState(int buttonIndex, const char* reason = "") {
    if (buttons[buttonIndex].triplePress.isActive) {
        buttons[buttonIndex].triplePress.count = 0;
        buttons[buttonIndex].triplePress.isActive = false;
        buttons[buttonIndex].triplePress.firstPressTime = 0;
        buttons[buttonIndex].triplePress.lastReleaseTime = 0;
        
        if (strlen(reason) > 0) {
            Serial.printf("%s Button P%d: Triple-press reset (%s)\n", 
                         buttons[buttonIndex].name, buttonIndex + 1, reason);
        }
    }
}

// Function to handle triple-press detection
bool handleTriplePress(int buttonIndex, unsigned long now, bool justPressed, bool justReleased, unsigned long pressDurationActual) {
    TriplePressState* tp = &buttons[buttonIndex].triplePress;
    
    // Check for timeout - reset if total time exceeded
    if (tp->isActive && (now - tp->firstPressTime) > TRIPLE_PRESS_TOTAL_TIMEOUT) {
        resetTriplePressState(buttonIndex, "timeout");
        return false;
    }
    
    // Handle button press
    if (justPressed) {
        if (!tp->isActive) {
            // Start new sequence
            tp->isActive = true;
            tp->count = 1;
            tp->firstPressTime = now;
            Serial.printf("%s Button P%d: Triple-press attempt 1/3\n", 
                         buttons[buttonIndex].name, buttonIndex + 1);
        } else {
            // Check pause between presses
            if (tp->lastReleaseTime > 0 && (now - tp->lastReleaseTime) > TRIPLE_PRESS_MAX_PAUSE) {
                resetTriplePressState(buttonIndex, "pause too long");
                // Start new sequence
                tp->isActive = true;
                tp->count = 1;
                tp->firstPressTime = now;
                Serial.printf("%s Button P%d: Triple-press attempt 1/3\n", 
                             buttons[buttonIndex].name, buttonIndex + 1);
            } else {
                // Continue sequence
                tp->count++;
                Serial.printf("%s Button P%d: Triple-press attempt %d/3\n", 
                             buttons[buttonIndex].name, buttonIndex + 1, tp->count);
            }
        }
    }
    
    // Handle button release
    if (justReleased && tp->isActive) {
        tp->lastReleaseTime = now;
        
        // Check if press was too long
        if (pressDurationActual > TRIPLE_PRESS_MAX_DURATION) {
            resetTriplePressState(buttonIndex, "press too long");
            return false;
        }
        
        // Check if we have 3 presses
        if (tp->count >= 3) {
            Serial.printf("%s Button P%d: Triple-press detected -> Force OFF\n", 
                         buttons[buttonIndex].name, buttonIndex + 1);
            
            // Force OFF state
            bool stateChanged = buttons[buttonIndex].isOn; // Only log if state actually changes
            buttons[buttonIndex].isOn = false;
            
            // Update LED and send state
            updateLED(buttonIndex);
            sendState(buttonIndex);
            
            // Show confirmation blink
            blinkLEDConfirmation(buttonIndex);
            
            // Reset triple-press state
            resetTriplePressState(buttonIndex);
            
            return true; // Indicate that triple-press was handled
        }
    }
    
    return false; // No triple-press detected
}

// Function for initial LED blinking
void blinkAllLeds() {
    for (int count = 0; count < BLINK_COUNT; count++) {
        // Turn on all LEDs
        for (int i = 0; i < BUTTON_COUNT; i++) {
            if (buttons[i].isMCP) {
                mcp.digitalWrite(buttons[i].ledPin, HIGH);  // MCP23017: HIGH = ON
            } else {
                digitalWrite(buttons[i].ledPin, HIGH);      // ESP32S3: Same logic = HIGH = ON
            }
        }
        delay(BLINK_DELAY);
        
        // Turn off all LEDs
        for (int i = 0; i < BUTTON_COUNT; i++) {
            if (buttons[i].isMCP) {
                mcp.digitalWrite(buttons[i].ledPin, LOW);   // MCP23017: LOW = OFF
            } else {
                digitalWrite(buttons[i].ledPin, LOW);       // ESP32S3: Same logic = LOW = OFF
            }
        }
        delay(BLINK_DELAY);
    }
}

void setupBLE() {
    // Generate unique device name with MAC address
    String deviceName = getUniqueDeviceName();
    Serial.printf("BLE device name: %s\n", deviceName.c_str());
    
    // Initialize BLE with unique device name
    BLEDevice::init(deviceName.c_str());
    
    // Set security callbacks
    BLEDevice::setSecurityCallbacks(new MySecurity());
    
    // Create server
    pServer = BLEDevice::createServer();
    pServer->setCallbacks(new MyServerCallbacks());
    
    // Create service
    BLEService *pService = pServer->createService(SERVICE_UUID);
    
    // Create characteristic for pressDuration
    pressDurationCharacteristic = pService->createCharacteristic(
                        CHARACTERISTIC_UUID,
                        BLECharacteristic::PROPERTY_READ   |
                        BLECharacteristic::PROPERTY_WRITE  |
                        BLECharacteristic::PROPERTY_NOTIFY
                      );
    
    // Add descriptor for notifications
    pressDurationCharacteristic->addDescriptor(new BLE2902());
    
    // Set callback for the characteristic
    pressDurationCharacteristic->setCallbacks(new PressDurationCallbacks());
    
    // Set default value (as string)
    char buffer[16];
    sprintf(buffer, "%d", pressDuration);
    pressDurationCharacteristic->setValue(buffer);
    
    // Start service
    pService->start();
    
    // Configure advertising optimally for iOS compatibility
    BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(SERVICE_UUID);
    pAdvertising->setScanResponse(true);
    pAdvertising->setMinPreferred(0x06);  // iOS requirement
    
    // Better iOS compatibility
    pAdvertising->setMinPreferred(0x00);  // Allows faster connections on Android
    
    // Start advertising with higher power
    esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_ADV, ESP_PWR_LVL_P9);
    
    // Configure BLE security
    esp_ble_auth_req_t auth_req = ESP_LE_AUTH_REQ_SC_MITM_BOND;
    esp_ble_io_cap_t iocap = ESP_IO_CAP_OUT;
    uint8_t key_size = 16;
    uint8_t init_key = ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK;
    uint8_t rsp_key = ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK;
    uint8_t auth_option = ESP_BLE_ONLY_ACCEPT_SPECIFIED_AUTH_DISABLE;
    uint8_t oob_support = ESP_BLE_OOB_DISABLE;
    
    esp_ble_gap_set_security_param(ESP_BLE_SM_AUTHEN_REQ_MODE, &auth_req, sizeof(auth_req));
    esp_ble_gap_set_security_param(ESP_BLE_SM_IOCAP_MODE, &iocap, sizeof(iocap));
    esp_ble_gap_set_security_param(ESP_BLE_SM_MAX_KEY_SIZE, &key_size, sizeof(key_size));
    esp_ble_gap_set_security_param(ESP_BLE_SM_ONLY_ACCEPT_SPECIFIED_SEC_AUTH, &auth_option, sizeof(auth_option));
    esp_ble_gap_set_security_param(ESP_BLE_SM_OOB_SUPPORT, &oob_support, sizeof(oob_support));
    esp_ble_gap_set_security_param(ESP_BLE_SM_SET_INIT_KEY, &init_key, sizeof(init_key));
    esp_ble_gap_set_security_param(ESP_BLE_SM_SET_RSP_KEY, &rsp_key, sizeof(rsp_key));
    
    // Start advertising
    BLEDevice::startAdvertising();
    
    Serial.println("BLE service started with PIN protection, ready for connections...");
    Serial.printf("PIN code is set to: %s\n", BLE_PIN);
}

void setup() {
    // Initialize serial interfaces immediately for debugging
    Serial.begin(115200);
    // CRITICAL FIX: Don't wait forever for Serial Monitor
    // USB chargers don't have Serial Monitor -> would hang forever
    unsigned long serialTimeout = millis() + 2000; // 2 second timeout
    while (!Serial && millis() < serialTimeout) {
        delay(10);
    }
    
    Serial.println("=== Andon System with MCP23017 + Triple-Press Override ===");
    Serial.println("5 Buttons: Green, Orange, Red (ESP32S3) + Blue, White (MCP23017)");
    Serial.println("Triple-Press: 3 quick presses (<300ms each, <500ms apart) force OFF");
    
    // Initialize I2C Bus with custom pins (like in test code)
    Wire.begin(SDA_PIN, SCL_PIN);
    Serial.printf("I2C initialized: SDA=GPIO%d, SCL=GPIO%d\n", SDA_PIN, SCL_PIN);
    
    // Short delay for I2C stabilization
    delay(100);
    
    // Initialize MCP23017 DIRECTLY (without scanner - it interferes!)
    Serial.println("Attempting to initialize MCP23017...");
    if (!mcp.begin_I2C(0x20)) {
        Serial.println("❌ ERROR: MCP23017 initialization failed!");
        Serial.println("⚠️ Starting without MCP23017 - only ESP32S3 buttons active");
        delay(3000);
        goto skip_mcp_init;
    }
    
    Serial.println("✅ MCP23017 successfully initialized!");
    
skip_mcp_init:
    
    // Set pins as input or output
    for (int i = 0; i < BUTTON_COUNT; i++) {
        if (buttons[i].isMCP) {
            // MCP23017 pins
            mcp.pinMode(buttons[i].btnPin, INPUT_PULLUP);  // Button with pullup
            mcp.pinMode(buttons[i].ledPin, OUTPUT);        // LED as output
            mcp.digitalWrite(buttons[i].ledPin, LOW);      // Turn off LED (LOW = OFF)
            Serial.printf("MCP23017 %s: Button=Pin%d, LED=Pin%d\n", 
                         buttons[i].name, buttons[i].btnPin, buttons[i].ledPin);
        } else {
            // ESP32S3 pins
            pinMode(buttons[i].btnPin, INPUT_PULLUP);      // Pullup activated
            pinMode(buttons[i].ledPin, OUTPUT);            // LED as output
            digitalWrite(buttons[i].ledPin, LOW);          // Turn off LED (LOW = OFF) - SAME logic as MCP!
            Serial.printf("ESP32S3 %s: Button=GPIO%d, LED=GPIO%d\n", 
                         buttons[i].name, buttons[i].btnPin, buttons[i].ledPin);
        }
        buttons[i].isOn = false; // Initial state is OFF
        
        // Initialize triple-press state
        buttons[i].triplePress.count = 0;
        buttons[i].triplePress.firstPressTime = 0;
        buttons[i].triplePress.lastReleaseTime = 0;
        buttons[i].triplePress.isActive = false;
    }
    
    // Blink all LEDs 3 times at startup
    Serial.println("Startup LED Test...");
    blinkAllLeds();
    
    // Initialize additional serial interface
    SerialExt.begin(115200, SERIAL_8N1, RX_PIN, TX_PIN);
    
    // Load stored value from non-volatile memory
    preferences.begin("button-config", true);
    pressDuration = preferences.getUInt("duration", 5000); // Default value if nothing is stored
    preferences.end();
    
    // Initialize BLE
    setupBLE();
    
    Serial.println("System started");
    Serial.printf("Current press duration for reset: %d ms (applies to all 5 buttons)\n", pressDuration);
    Serial.println("Button mapping:");
    Serial.println("P1=Green, P2=Orange, P3=Red, P4=Blue, P5=White");
    Serial.println("⚠️  GPIO3 (Green Button) is JTAG Pin - as intended!");
    Serial.println("Triple-Press Override: 3 quick presses force OFF with 3x LED blink confirmation");
    
    // No startup messages on SerialExt, as it should only output button states
}

void loop() {
    unsigned long now = millis(); // Time in milliseconds
    
    // BLE input processing: Check if a timeout has occurred for collected characters
    if (receivedChars.length() > 0 && (now - lastCharTime) > CHAR_TIMEOUT) {
        Serial.println("Timeout: Processing received value due to time expiration");
        processReceivedValue();
    }
    
    // Button logic for all 5 buttons (ESP32S3 + MCP23017)
    // Reduce I2C load: Only poll every 25ms instead of 10ms
    static unsigned long lastButtonCheck = 0;
    if (now - lastButtonCheck < 25) {
        return; // Too early for next poll
    }
    lastButtonCheck = now;
    
    for (int i = 0; i < BUTTON_COUNT; i++) {
        bool state = readButtonState(i); // Button pressed?
        
        // Debounce: Check if the state is stable longer than the debounce time
        if (state != buttons[i].lastState) {
            buttons[i].lastDebounceTime = now;
        }
        
        if ((now - buttons[i].lastDebounceTime) > DEBOUNCE_DELAY) {
            // If the state is stable and has changed
            if (state != buttons[i].isPressed) {
                bool justPressed = false;
                bool justReleased = false;
                
                buttons[i].isPressed = state;
                
                // When the button is pressed
                if (buttons[i].isPressed) {
                    buttons[i].pressTime = now;
                    justPressed = true;
                    Serial.printf("%s Button P%d pressed\n", buttons[i].name, i + 1);
                } else {
                    // When the button is released
                    justReleased = true;
                    unsigned long pressDurationActual = now - buttons[i].pressTime;
                    
                    // First check for triple-press
                    bool triplePressed = handleTriplePress(i, now, justPressed, justReleased, pressDurationActual);
                    
                    // If triple-press was handled, skip normal button logic
                    if (!triplePressed) {
                        bool stateChanged = false;
                        
                        // If the button was pressed longer than the configured time, set state to ON
                        if (pressDurationActual > pressDuration) {
                            if (!buttons[i].isOn) {
                                buttons[i].isOn = true; // Set state to ON (activate alarm)
                                stateChanged = true;
                                Serial.printf("%s Button P%d: LONG press (%lu ms) -> ON\n", 
                                             buttons[i].name, i + 1, pressDurationActual);
                            }
                        } else {
                            // Button was pressed shorter than the configured time - set state to OFF
                            if (buttons[i].isOn) {
                                buttons[i].isOn = false; // Set state to OFF (problem solved)
                                stateChanged = true;
                                Serial.printf("%s Button P%d: SHORT press (%lu ms) -> OFF\n", 
                                             buttons[i].name, i + 1, pressDurationActual);
                            }
                        }
                        
                        // If the state has changed, update LED and send state
                        if (stateChanged) {
                            updateLED(i);
                            sendState(i);
                        }
                    }
                }
                
                // Handle triple-press on button press (for counting)
                if (justPressed) {
                    handleTriplePress(i, now, justPressed, false, 0);
                }
            }
        }
        
        // Save the last state of the button
        buttons[i].lastState = state;
        
        // Check for triple-press timeouts
        if (buttons[i].triplePress.isActive) {
            if ((now - buttons[i].triplePress.firstPressTime) > TRIPLE_PRESS_TOTAL_TIMEOUT) {
                resetTriplePressState(i, "timeout");
            }
        }
    }
    
    // BLE management: If connected, regularly update the current value
    static unsigned long lastBleUpdate = 0;
    if (deviceConnected && (now - lastBleUpdate > 2000)) {
        char buffer[16];
        sprintf(buffer, "%d", pressDuration);
        pressDurationCharacteristic->setValue(buffer);
        pressDurationCharacteristic->notify();
        lastBleUpdate = now;
    }
    
    // Longer pause to reduce I2C bus load
    delay(25);
}