# MeshWave Pager - Installation & Setup Guide

Complete step-by-step guide for hardware assembly, firmware flashing, and initial configuration.

---

## 📦 Hardware Components

Before starting, ensure you have all required components:

### Essential Components
- 1x Seeed Studio XIAO ESP32S3 (bare PCB or with headers)
- 1x SSD1309 OLED Display (128x64, 2.42", I2C interface)
- 1x MCP23017 I2C I/O Expander Module
- 1x KY-040 Rotary Encoder with push button
- 1x Piezo Buzzer (5V tolerant)
- 1x 18650 Li-Ion Battery (optional, for portable use)
- Jumper wires (breadboard compatible)
- Resistors (as needed for voltage divider, typically included in encoder module)

### Tools Required
- USB-C cable (for programming and power)
- Soldering iron + solder (if headers need soldering)
- Breadboard (optional, for prototyping)
- Multimeter (for debugging connections)
- Arduino IDE 2.0+ OR PlatformIO

### Optional Components
- 18650 Battery Charger
- Level shifter (if using 5V serial devices)
- Heat sink (for intense Wi-Fi/Bluetooth use)

---

## 🔌 Hardware Wiring

### Display Connection (I2C)

Connect the SSD1309 OLED to the XIAO ESP32S3's I2C pins:

```
SSD1309 OLED      XIAO ESP32S3
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
VCC         ——→   3.3V
GND         ——→   GND
SCL         ——→   GPIO 2 (D2/SCL)
SDA         ——→   GPIO 1 (D1/SDA)
```

**Note**: On some OLED modules, the pin labels might be different. Look for power pins (VCC/GND) and two data pins (usually labeled I2C, SCL/SDA, or CLK/DAT). Double-check against your specific module's datasheet.

### Encoder Connection (I2C via MCP23017)

The rotary encoder connects through an MCP23017 I2C expander at address 0x20:

```
MCP23017 Expander    XIAO ESP32S3
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
VCC              ——→   3.3V
GND              ——→   GND
SCL              ——→   GPIO 2 (D2/SCL) [Shared I2C bus with display]
SDA              ——→   GPIO 1 (D1/SDA) [Shared I2C bus with display]
A0 (ADDR pin)    ——→   GND            [Sets I2C address to 0x20]

KY-040 Encoder   MCP23017
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
CLK         ——→   GPA2 (Pin 12)
DT          ——→   GPA1 (Pin 11)
SW          ——→   GPA3 (Pin 13)
+           ——→   3.3V
GND         ——→   GND
```

**I2C Address Configuration**: The MCP23017 has A0, A1, A2 address pins. When all three are tied to GND, the I2C address is 0x20 (default for this project). If you need multiple expanders, tie them high to create different addresses (0x21, 0x22, etc.), but you'll need to modify the code accordingly.

### Buzzer Connection

Connect the piezo buzzer directly to GPIO 3:

```
Piezo Buzzer    XIAO ESP32S3
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
Red (+)    ——→   GPIO 3 (D3)
Black (-)  ——→   GND
```

**Note**: If using a high-power buzzer (>50mA), add a small transistor (2N2222 or similar) to amplify the GPIO signal. A 1k resistor between GPIO 3 and the transistor base, then collector to buzzer+, emitter to GND.

### Serial Communication (UART1)

Connect the secondary controller or Andon Mesh Vision gateway to UART1:

```
Secondary Controller    XIAO ESP32S3
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
TX              ——→   GPIO 44 (RX1)
RX              ——→   GPIO 43 (TX1)
GND             ——→   GND
```

**Baud Rate**: 115200, 8 data bits, no parity, 1 stop bit (8N1)

**Logic Level**: The XIAO ESP32S3 operates at 3.3V logic. If your gateway uses 5V RS232, add a logic level shifter.

### Battery Connection (Optional)

If using battery power, connect directly to the battery pads on the XIAO ESP32S3 underside:

```
18650 Li-Ion       XIAO ESP32S3
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
Positive (+)  ——→   BAT+ pad
Negative (-)  ——→   BAT- pad
```

**Polarity Warning**: Incorrect polarity will destroy the board. The BAT- pad is on the side closest to the USB port; BAT+ is on the opposite side.

**Charging**: When USB power is connected while the battery is attached, the onboard charging circuit automatically charges the battery at ~50mA. A red LED indicates charging status.

### Complete Wiring Diagram

```mermaid
graph TB
    subgraph Microcontroller["Microcontroller (XIAO ESP32S3)"]
        MCU["ESP32S3<br/>240MHz Dual-Core"]
    end
    
    subgraph Display["Display System"]
        OLED["SSD1309 OLED<br/>128x64"]
        OI2C["(I2C)"]
    end
    
    subgraph Input["Input System"]
        MCP["MCP23017<br/>I2C Expander"]
        ENC["KY-040<br/>Rotary Encoder"]
        MI2C["(I2C)"]
    end
    
    subgraph Audio["Audio System"]
        BUZ["Piezo Buzzer"]
    end
    
    subgraph Comms["Communication"]
        UART["UART1<br/>115200 baud"]
    end
    
    subgraph Power["Power System"]
        USB["USB-C<br/>5V"]
        BAT["18650 Li-Ion<br/>3.7V"]
        CHRG["Onboard<br/>Charger"]
    end
    
    MCU -->|I2C: GPIO1,2| OI2C
    OI2C --> OLED
    
    MCU -->|I2C: GPIO1,2| MI2C
    MI2C --> MCP
    MCP --> ENC
    
    MCU -->|GPIO3| BUZ
    
    MCU -->|GPIO43,44| UART
    
    USB --> CHRG
    BAT --> CHRG
    CHRG --> MCU
    
    style MCU fill:#ff6b6b,color:#fff
    style OLED fill:#45b7d1,color:#fff
    style MCP fill:#96ceb4,color:#000
    style BUZ fill:#dfe6e9,color:#000
    style UART fill:#ffeaa7,color:#000
    style CHRG fill:#a29bfe,color:#fff
```

---

## 💻 Software Installation

### Option 1: Arduino IDE (Recommended for Beginners)

1. **Download and Install Arduino IDE**
   - Go to https://www.arduino.cc/en/software
   - Download Arduino IDE 2.0 or later
   - Install for your operating system

2. **Add ESP32 Board Support**
   - Open Arduino IDE
   - Go to Tools → Boards Manager
   - Search for "esp32"
   - Click "esp32 by Espressif Systems" and click Install (choose version 2.0.14 or later)
   - Wait for installation to complete (~5 minutes)

3. **Install Required Libraries**
   - Go to Sketch → Include Library → Manage Libraries
   - Search and install each:
     - "Adafruit MCP23017 Arduino Library" by Adafruit
     - "ArduinoJson" by Benoit Blanchon (version 6.21.0 or later)
     - "U8g2" by Oliver Kraus (version 2.34.22 or later)

4. **Clone or Download MeshWave Code**
   - Download the MeshWave Pager repository
   - Extract the ZIP file
   - Open main.cpp in Arduino IDE

5. **Configure Board Settings**
   - Tools → Board → ESP32 → "XIAO_ESP32S3"
   - Tools → Port → Select your USB port
   - Tools → Upload Speed → 921600

6. **Upload Firmware**
   - First, put the board in bootloader mode:
     - Hold the BOOT button
     - Press the RST (Reset) button
     - Release the BOOT button
     - The LED should turn off, indicating bootloader mode
   - Click the Upload button (arrow icon)
   - Wait for "Leaving... Hard resetting via RTS pin..." message

### Option 2: PlatformIO (Recommended for Advanced Users)

1. **Install PlatformIO**
   - Install VS Code: https://code.visualstudio.com
   - Open VS Code
   - Go to Extensions (Ctrl+Shift+X)
   - Search "PlatformIO IDE"
   - Click Install

2. **Open the Project**
   - File → Open Folder
   - Select the MeshWave Pager directory
   - PlatformIO will detect it's an ESP32 project

3. **Build and Upload**
   - Click the PlatformIO house icon in the left sidebar
   - Click "Upload" under your project name
   - Or use Ctrl+Alt+U shortcut

---

## ⚡ Testing the Installation

### Hardware Test 1: Display

Once firmware is loaded:

1. The display should show "Initializing..." for 2 seconds
2. Then display the "Welcome to MeshWave" screen
3. You should see "NGIS PTE LTD - MeshWave Pager" at the bottom

If nothing appears, check:
- I2C wiring (SCL/SDA connections)
- Display power (3.3V visible on multimeter)
- I2C address (should be 0x3C for SSD1309 displays)

### Hardware Test 2: Encoder

1. Gently rotate the encoder dial left/right
2. Any movement should wake the display from screensaver
3. Rotating should navigate between messages (once messages are added)
4. Click (push down) the encoder button
5. You should hear the buzzer produce a "Wup-Wup" pattern

If encoder doesn't respond:
- Check MCP23017 I2C connection (separate from display I2C bus)
- Verify A0, A1, A2 address pins are grounded (0x20 address)
- Check encoder wiring to MCP pins

### Hardware Test 3: Serial Communication

1. Open a serial monitor at 115200 baud (Arduino IDE: Tools → Serial Monitor)
2. You should see startup messages like:
   ```
   === Andon System - Message Receiver (MODULAR) ===
   Display: SSD1309 2.42" OLED 128x64
   Rotary Encoder: KY-040 with Grey Code State Machine
   MCP23017 successfully initialized!
   System started - waiting for messages
   ```

If no serial output:
- Check USB cable (some USB cables are power-only, not data)
- Verify COM port is correct
- Try different baud rates (maybe previous code used different rate)

### Hardware Test 4: Sending a Test Message

1. In the Serial Monitor, send:
   ```
   MW01Test message - this is a test!
   ```

2. The pager should:
   - Play the "Wup-Wup" buzzer alarm
   - Display the message on the screen
   - Show page counter [1/1]
   - Show magic word "MW01" in top right

---

## ⚙️ Initial Configuration

Once hardware is verified, configure the device via OTA commands:

### Check Current Configuration

Send:
```json
{"CMD":"STATUS"}
```

The pager will display all current settings. Serial output shows:
```
📋 Configuration Status:
  buzzer_duration: 5000 ms
  display_contrast: 128
  screensaver_timeout: 60000 ms
  magic_word: MW01
```

### Set Magic Word (Important!)

Each pager should have a unique magic word for identification by Andon Mesh Vision:

```json
{"CMD":"SET","KEY":"magic_word","VALUE":"FLT01"}
```

This sets the magic word to "FLT01". Now messages must start with "FLT01" to be accepted.

### Adjust Buzzer Duration for Environment

For very noisy factory environments:
```json
{"CMD":"SET","KEY":"buzzer_duration","VALUE":10000}
```

For quiet environments:
```json
{"CMD":"SET","KEY":"buzzer_duration","VALUE":3000}
```

### Adjust Display Brightness

In bright factory lighting, increase contrast:
```json
{"CMD":"SET","KEY":"display_contrast","VALUE":255}
```

In dim environments, lower it:
```json
{"CMD":"SET","KEY":"display_contrast","VALUE":64}
```

---

## 🔋 Battery Operation

### First Charge

1. Connect 18650 battery to BAT+/BAT- pads
2. Connect USB-C cable to a 5V power source
3. Red LED should light up (charging indicator)
4. After 1-2 hours, LED turns off (fully charged)

### Operating Time

Typical operation on a single 18650 charge:
- **Typical factory use** (20 messages/day, frequent navigation): 4-5 days
- **Idle use** (5 messages/day): 7-10 days
- **Heavy use** (100+ messages/day): 1-2 days

The ESP32S3 deep sleep (when screensaver is active) uses ~0.1mA, but this is rarely reached in active factory use.

### Extending Battery Life

1. Increase screensaver timeout to reasonable level (default 60 seconds is good)
2. Reduce display contrast if lighting allows
3. Use shorter buzzer durations to avoid long continuous drain
4. Consider using lower processor frequency if messaging is infrequent

---

## 🐛 Troubleshooting

### Symptom: Display shows nothing

**Check**:
- 3.3V present on display VCC pin
- GND properly connected
- SCL/SDA connected to GPIO 1 and 2
- Try resetting: press RST button on XIAO board
- Try pressing BOOT button during Serial Monitor output to see if board is alive

### Symptom: Encoder not responding

**Check**:
- MCP23017 separately powered at 3.3V
- I2C address is 0x20 (all address pins to GND)
- CLK to MCP pin 12, DT to pin 11, SW to pin 13
- Serial Monitor shows "MCP23017 successfully initialized!" on boot

### Symptom: Buzzer not sounding

**Check**:
- Buzzer positive connected to GPIO 3
- Buzzer negative connected to GND
- Buzzer rated for at least 3.3V (piezo buzzers usually tolerate 3-12V)
- Try manually sending message to trigger alarm

### Symptom: Serial messages not received

**Check**:
- Baud rate is exactly 115200 in both sender and pager
- Message has correct magic word prefix (e.g., "MW01Test")
- Message ends with newline (\n) or closing brace (})
- TX/RX lines not swapped (TX from sender to RX on pager)
- No other device using UART1 simultaneously

### Symptom: Configuration commands not working

**Check**:
- JSON is valid (use online JSON validator if unsure)
- Message ends with newline or closing brace
- Parameter names match exactly: "buzzer_duration", "display_contrast", etc.
- Values are within allowed ranges
- No magic word prefix needed for config commands (only regular messages)

---

## 📞 Support

If issues persist after troubleshooting:

1. **Capture Serial Output**: Copy all output from Serial Monitor
2. **Document Configuration**: Send `{"CMD":"STATUS"}` and capture output
3. **Describe the Problem**: What were you trying to do? What happened?
4. **Include Hardware Details**: Which variant of XIAO, which OLED model, etc.

Contact:
**NGIS PTE LTD**  
Email: info@ng-is.com  
Contact: Christian Zeh

---

## ✅ Commissioning Checklist

Before deploying to production:

- [ ] Firmware uploads successfully
- [ ] Display shows welcome screen
- [ ] Encoder navigates messages smoothly
- [ ] Buzzer sounds with correct pattern
- [ ] Test message received with correct magic word
- [ ] Test message rejected without magic word
- [ ] OTA configuration commands work
- [ ] Settings persist after power cycle
- [ ] Screensaver activates at 60 seconds
- [ ] Encoder activity wakes display
- [ ] Battery charges when USB connected
- [ ] Serial baud rate verified (115200)
- [ ] Unique magic word assigned to device

---

**Installation Complete! Your MeshWave Pager is ready for production use.** 🎉