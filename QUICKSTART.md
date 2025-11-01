# 🚀 MeshWave Pager - Quick Start (5 Minutes)

Get your MeshWave Pager up and running in minutes.

---

## ⚡ The 30-Second Overview

MeshWave Pager is a wearable alert device that receives targeted notifications from your Andon Mesh Vision system. When a production worker needs materials or maintenance, the assigned operator's pager beeps and displays the exact request.

---

## 🔧 What You Need

- XIAO ESP32S3 board
- SSD1309 OLED display (128x64)
- KY-040 rotary encoder + MCP23017 I2C expander
- Piezo buzzer
- USB-C cable for programming
- Optional: 18650 Li-Ion battery for wireless operation

See **INSTALL.md** for detailed wiring diagrams.

---

## 📥 Flash the Firmware (2 Minutes)

### Using Arduino IDE

1. Download & install [Arduino IDE 2.0+](https://www.arduino.cc/en/software)

2. Add ESP32 board support:
   - Tools → Boards Manager → Search "esp32" → Install "esp32 by Espressif Systems"

3. Install libraries (Sketch → Include Library → Manage Libraries):
   - `Adafruit MCP23017 Arduino Library`
   - `ArduinoJson` (v6.21.0+)
   - `U8g2` (v2.34.22+)

4. Open `main.cpp` from MeshWave folder

5. Set board: **Tools → Board → ESP32 → XIAO_ESP32S3**

6. Hold BOOT button, press RST, release BOOT (enters bootloader mode)

7. Click **Upload** (arrow icon)

That's it! The display should show "Welcome to MeshWave" after 2 seconds.

### Using PlatformIO

```bash
# From project folder
pio run -t upload
```

---

## 💬 Send Your First Message (1 Minute)

Open **Serial Monitor** (Tools → Serial Monitor) at **115200 baud**.

Type:
```
MW01Hello from Andon System!
```

Press Enter. Your pager should:
1. **Beep** with a "Wup-Wup" alarm pattern
2. **Display** your message
3. Show **[1/1]** (page counter) and **MW01** (magic word)

---

## ⚙️ Configure Magic Word (1 Minute)

Each operator should have a unique magic word. Send:

```json
{"CMD":"SET","KEY":"magic_word","VALUE":"FLT03"}
```

Now only messages starting with `FLT03` will be accepted. Example:

```
FLT03Material request: 200x TypeA from Bin 45
```

---

## 🎯 Basic Operations

| Action | What It Does |
|--------|--------------|
| **Rotate encoder left/right** | Navigate between messages |
| **Press encoder button once** | Mute buzzer during alarm |
| **Press encoder button twice quickly** | Delete current message (confirm with Yes/No) |
| **Hold encoder button 3 seconds** | Clear all messages (confirm with Yes/No) |
| **Wait 60 seconds inactive** | Display turns off (screensaver) |
| **Any encoder movement** | Wakes display from screensaver |

---

## 📝 OTA Configuration Commands

All configuration is done via simple JSON over serial. No USB unplugging needed!

### Check All Settings
```json
{"CMD":"STATUS"}
```

### Change Buzzer Duration (milliseconds)
```json
{"CMD":"SET","KEY":"buzzer_duration","VALUE":8000}
```

### Change Display Brightness (0-255)
```json
{"CMD":"SET","KEY":"display_contrast","VALUE":200}
```

### Change Screensaver Timeout (milliseconds)
```json
{"CMD":"SET","KEY":"screensaver_timeout","VALUE":120000}
```

### Change Magic Word
```json
{"CMD":"SET","KEY":"magic_word","VALUE":"MAINT02"}
```

---

## 🔌 Using Battery

1. Solder 18650 battery to **BAT+** and **BAT-** pads on the board underside
   - **BAT-** is closer to USB port
   - **BAT+** is on the opposite side

2. Connect USB-C to charge the battery

3. Red LED indicates charging status (off when fully charged)

4. Typical usage: **4-7 days per charge** depending on message frequency

---

## 🛠️ Integrating with Andon Mesh Vision

From your central system, simply send messages to the pager's UART port:

```
[Gateway/Controller] → Serial TX → ESP32S3 RX (GPIO 44)
```

Each message must:
1. Start with the pager's **magic word** (e.g., "FLT01")
2. End with newline character (\n)
3. Be transmitted at **115200 baud, 8N1**

Example message flow:
```
// Operator at Station A presses "Material Request" button
Gateway reads event from Andon database:
  - Request type: Material
  - Assigned operator: Forklift #1 (magic word: FLT01)
  - Quantity: 500 units
  - SKU: ABC-123
  - Location: Bin 34

Gateway sends to pager:
  FLT01Material: 500x ABC-123 from Bin 34

Pager receives:
  ✓ "FLT01" prefix matches → Accept
  ✓ Buzzer sounds "Wup-Wup"
  ✓ Display shows: "Material: 500x ABC-123 from Bin 34"
```

---

## 📊 Display Layout

```
┌─────────────────────────────────┐
│[1/5]          MW01              │  ← Page counter / Magic word
├─────────────────────────────────┤
│                                 │
│  Material Request: 500x         │  ← Message content
│  TypeA from Bin 45              │  (auto-scales font)
│                                 │
│                                 │
│                                 │
├─────────────────────────────────┤
│ 1x:Mute  2x:Del  3s:Clear      │  ← Navigation hints
└─────────────────────────────────┘
```

---

## 🎵 Alarm Pattern

The characteristic "Wup-Wup" sound is optimized for factory environments:

```
200ms ON  150ms OFF  200ms ON  400ms OFF  [repeat for configured duration]
  ▄▄▄       __       ▄▄▄        ____
```

**Why this pattern?**
- Easy to distinguish from other alerts
- Two short bursts catch attention without creating alarm fatigue
- Long pause (400ms) gives operators time to grab the pager

---

## ✅ Verification Checklist

Quick check that everything works:

```bash
# 1. Firmware loads and shows welcome screen
   → ✓ Display working

# 2. Test message received: "MW01Test"
   → ✓ Buzzer, serial, and message storage working

# 3. Configuration: {"CMD":"STATUS"}
   → ✓ OTA system working

# 4. Magic word change: {"CMD":"SET","KEY":"magic_word","VALUE":"TEST"}
   → ✓ Configuration persistence working

# 5. Encoder rotation navigates messages
   → ✓ Input handling working

# 6. Power cycle: Unplug, replug USB
   → ✓ Messages still in storage? Persistence working!
```

---

## 🐛 Quick Troubleshooting

| Issue | Solution |
|-------|----------|
| No display | Check I2C wires (GPIO 1, 2), verify 3.3V to display |
| Encoder not responding | Check MCP23017 power and I2C (same bus as display) |
| No buzzer | Check GPIO 3 wiring to buzzer |
| Serial not working | Verify 115200 baud, check USB cable (must support data) |
| Messages rejected | Verify magic word prefix (default "MW01") |

See **INSTALL.md** → **Troubleshooting** for detailed help.

---

## 📚 Next Steps

1. **Read the full documentation**: See **README.md** for architecture details, OTA system overview, and integration scenarios

2. **Understand the code structure**: Each function is in its own module (`display.cpp`, `encoder.cpp`, etc.) with clear comments

3. **Customize for your factory**:
   - Adjust buzzer duration for your noise level
   - Set brightness appropriate to your lighting
   - Assign unique magic words to each operator

4. **Integrate with Andon Mesh Vision**:
   - Contact NGIS: info@ng-is.com
   - Provide magic word list for your operators
   - Configure your gateway to send messages to pager UART

---

## 💡 Pro Tips

- **Multiple Pagers?** Give each a unique magic word (e.g., FLT01, FLT02, MAINT01, etc.)
- **Noisy Factory?** Increase `buzzer_duration` to 10000 or 15000 ms
- **Low Battery?** Set `screensaver_timeout` to 30000 (30s) to conserve power
- **Test Mode?** Use magic word "TEST" during development

---

## 📞 Need Help?

- **Technical Questions**: info@ng-is.com
- **Integration Support**: Ask NGIS about your Andon Mesh Vision setup
- **Hardware Issues**: See **INSTALL.md** troubleshooting section

---

**Ready to go? Connect your pager to Andon Mesh Vision and start receiving alerts!** 🎉

Next: Read **README.md** for full system documentation.