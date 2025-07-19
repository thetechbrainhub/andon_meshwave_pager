# Andon System with MCP23017 I2C GPIO Expander

## 📋 Overview

The **Andon System** is an industrial production monitoring solution that provides real-time status feedback through color-coded buttons and LEDs. Originally developed for manufacturing environments, Andon systems help operators signal problems, request assistance, or indicate completion of tasks.

This implementation uses the **XIAO ESP32S3** microcontroller with an **MCP23017 I2C GPIO expander** to provide **one monitoring station with 5 independent channels**, each with a button and LED indicator.

### 🎯 Key Features

- **5 Independent Channels**: Green, Orange, Red, Blue, White
- **Dual Press Logic**: Short press (problem solved) vs Long press (activate alarm)
- **Wireless Configuration**: Bluetooth Low Energy (BLE) for parameter adjustment
- **JSON Output**: Real-time status via serial interface for integration
- **Expandable Design**: Uses I2C expander for additional inputs/outputs
- **Industrial Grade**: Robust debouncing and error handling

## 🏭 What is an Andon System?

**Andon** (Japanese: アンドン) is a lean manufacturing tool that gives workers the ability to stop production when a problem occurs. The system typically uses visual signals (lights, displays) to communicate status across the production floor.

### Common Use Cases:
- **Quality Control**: Signal when defective products are detected
- **Maintenance**: Request technical support for equipment issues
- **Supply Chain**: Indicate material shortages or replenishment needs
- **Process Control**: Show completion status of manufacturing steps
- **Safety**: Alert supervisors to safety concerns

## 🎮 How It Works

### Button Logic
Each channel has a **dual-function button**:

| Press Type | Duration | Action | LED State | JSON Output |
|------------|----------|--------|-----------|-------------|
| **Short Press** | < 5 seconds | Problem Solved | OFF | `{"P1":"OFF"}` |
| **Long Press** | > 5 seconds | Activate Alarm | ON | `{"P1":"ON"}` |

### Visual Feedback
- **LED OFF**: Channel normal, no issues
- **LED ON**: Alert active, attention required
- **Startup Blink**: All LEDs blink 3 times to verify functionality

### Channel Mapping
| Channel | Color | JSON ID | Hardware |
|---------|-------|---------|----------|
| Channel 1 | Green | P1 | ESP32S3 Direct |
| Channel 2 | Orange | P2 | ESP32S3 Direct |
| Channel 3 | Red | P3 | ESP32S3 Direct |
| Channel 4 | Blue | P4 | MCP23017 Expander |
| Channel 5 | White | P5 | MCP23017 Expander |

## 📱 Configuration

### Bluetooth Low Energy (BLE) Setup

1. **Device Discovery**: Look for device named `AndonXXXXXX` (where XXXXXX is part of MAC address)
2. **Pairing**: Enter PIN `123456` when prompted
3. **Configuration**: Send press duration value (1000-30000 milliseconds)

### Configuration Examples
- Send `3000` = 3 second threshold
- Send `10000` = 10 second threshold
- Send `5000` = 5 second threshold (default)

## 📊 System Architecture

```mermaid
graph TB
    subgraph "XIAO ESP32S3"
        MCU[ESP32S3 Microcontroller]
        BLE[Bluetooth LE]
        UART[Serial Output]
        GPIO[Direct GPIO Pins]
        I2C[I2C Controller]
    end
    
    subgraph "MCP23017 Expander"
        EXP[MCP23017 Chip]
        PINS[16 GPIO Pins]
    end
    
    subgraph "Channels 1-3 (Direct)"
        BTN1[Green Button]
        LED1[Green LED]
        BTN2[Orange Button] 
        LED2[Orange LED]
        BTN3[Red Button]
        LED3[Red LED]
    end
    
    subgraph "Channels 4-5 (Expanded)"
        BTN4[Blue Button]
        LED4[Blue LED]
        BTN5[White Button]
        LED5[White LED]
    end
    
    subgraph "External Systems"
        PHONE[📱 BLE Device]
        SYSTEM[🖥️ Production System]
    end
    
    MCU --> GPIO
    MCU --> I2C
    MCU --> BLE
    MCU --> UART
    
    I2C --> EXP
    EXP --> PINS
    
    GPIO --> BTN1
    GPIO --> LED1
    GPIO --> BTN2
    GPIO --> LED2
    GPIO --> BTN3
    GPIO --> LED3
    
    PINS --> BTN4
    PINS --> LED4
    PINS --> BTN5
    PINS --> LED5
    
    BLE <--> PHONE
    UART --> SYSTEM
    
    classDef hardware fill:#e1f5fe
    classDef software fill:#f3e5f5
    classDef interface fill:#e8f5e8
    
    class MCU,EXP hardware
    class BLE,UART,I2C,GPIO software
    class BTN1,BTN2,BTN3,BTN4,BTN5,LED1,LED2,LED3,LED4,LED5 interface
```

## 🔄 System Flow

```mermaid
flowchart TD
    START([System Startup]) --> INIT[Initialize Hardware]
    INIT --> BLINK[LED Test - Blink All]
    BLINK --> BLE_START[Start BLE Advertising]
    BLE_START --> READY[System Ready]
    
    READY --> SCAN[Scan All Buttons]
    SCAN --> BTN_CHECK{Button Pressed?}
    
    BTN_CHECK -->|No| DELAY[Wait 25ms]
    DELAY --> SCAN
    
    BTN_CHECK -->|Yes| DEBOUNCE[Debounce 50ms]
    DEBOUNCE --> MEASURE[Measure Press Duration]
    
    MEASURE --> DURATION{Press Duration?}
    DURATION -->|Short < 5s| SHORT[Turn OFF]
    DURATION -->|Long > 5s| LONG[Turn ON]
    
    SHORT --> UPDATE_LED1[Update LED State]
    LONG --> UPDATE_LED2[Update LED State]
    
    UPDATE_LED1 --> JSON1[Send JSON: OFF]
    UPDATE_LED2 --> JSON2[Send JSON: ON]
    
    JSON1 --> SCAN
    JSON2 --> SCAN
    
    subgraph "BLE Configuration"
        BLE_CONN[BLE Connected] --> CONFIG[Receive Duration]
        CONFIG --> VALIDATE[Validate 1000-30000ms]
        VALIDATE --> STORE[Store in Flash]
        STORE --> APPLY[Apply to All Buttons]
    end
    
    classDef start fill:#c8e6c9
    classDef process fill:#bbdefb
    classDef decision fill:#fff3e0
    classDef output fill:#f8bbd9
    
    class START,READY start
    class INIT,BLINK,DEBOUNCE,MEASURE process
    class BTN_CHECK,DURATION decision
    class SHORT,LONG,JSON1,JSON2 output
```

## 📋 Installation & Setup

### Software Requirements
- **PlatformIO** (recommended) or **Arduino IDE**
- **ESP32 Board Package** v2.0.0+
- **Adafruit MCP23017 Library** v2.0.2+

### PlatformIO Installation
```ini
[env:seeed_xiao_esp32s3]
platform = espressif32@^6.4.0
board = seeed_xiao_esp32s3
framework = arduino

lib_deps = 
    adafruit/Adafruit MCP23017 Arduino Library@^2.0.2

build_flags = 
    -DCORE_DEBUG_LEVEL=1
    -DBOARD_HAS_PSRAM
    -DCONFIG_BT_ENABLED=1
    -DCONFIG_BLUEDROID_ENABLED=1
```

### Upload Process
1. Connect XIAO ESP32S3 via USB-C
2. Select correct board and port
3. Upload firmware
4. Open serial monitor (115200 baud) to verify operation

## 📡 Integration

### JSON Output Format
The system outputs JSON messages via serial interface (GPIO43/44):

```json
{"P1":"ON"}    // Channel 1 (Green) - Alarm Active
{"P2":"OFF"}   // Channel 2 (Orange) - Problem Solved  
{"P3":"ON"}    // Channel 3 (Red) - Alarm Active
{"P4":"OFF"}   // Channel 4 (Blue) - Problem Solved
{"P5":"ON"}    // Channel 5 (White) - Alarm Active
```

### Integration Examples

#### Python Integration
```python
import serial
import json

ser = serial.Serial('/dev/ttyUSB0', 115200)
while True:
    line = ser.readline().decode('utf-8').strip()
    try:
        data = json.loads(line)
        channel = list(data.keys())[0]
        status = data[channel]
        print(f"Channel {channel}: {status}")
    except json.JSONDecodeError:
        pass
```

#### Node.js Integration
```javascript
const SerialPort = require('serialport');
const port = new SerialPort('/dev/ttyUSB0', { baudRate: 115200 });

port.on('data', (data) => {
    try {
        const json = JSON.parse(data.toString());
        console.log('Channel Update:', json);
    } catch (e) {
        // Invalid JSON, ignore
    }
});
```

## 📊 Performance Specifications

- **Response Time**: < 50ms button debounce
- **I2C Speed**: 100kHz (standard mode)
- **Polling Rate**: 40Hz (25ms intervals)
- **Power Consumption**: ~80mA @ 3.3V (all LEDs on)
- **Communication**: 115200 baud UART
- **BLE Range**: ~10m (depending on environment)

## 📄 License

**Copyright © 2025 Christian Zeh. All rights reserved.**

**PROPRIETARY AND CONFIDENTIAL**

This software is the proprietary information of Christian Zeh.
Use, disclosure, reproduction, or distribution of this software, in whole
or in part, is strictly prohibited without the prior written consent of
the copyright owner.

This software is provided "AS IS" without warranty of any kind, express
or implied, including but not limited to the warranties of merchantability,
fitness for a particular purpose, and non-infringement. In no event shall
the copyright owner be liable for any claim, damages, or other liability,
whether in an action of contract, tort, or otherwise, arising from, out of,
or in connection with this software or the use or other dealings in this software.

Unauthorized copying, modification, distribution, or use of this software
is a violation of applicable laws and may result in severe civil and
criminal penalties.

For licensing inquiries, contact: thetechbrainhub@gmail.com

---

**Industrial IoT Solution by Christian Zeh**