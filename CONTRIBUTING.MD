# Contributing to MeshWave Pager

Thank you for your interest in contributing to the MeshWave Pager project. This document outlines guidelines and procedures for contributors.

## ⚖️ Important: Proprietary Software

Please understand that **MeshWave Pager is proprietary software** owned by NGIS PTE LTD. 

By contributing to this project, you agree that:

- All contributions become property of NGIS PTE LTD
- Your contributions must not violate any third-party intellectual property rights
- You are authorized to grant NGIS PTE LTD all rights to your contributions
- Contributions may be used in commercial products without attribution beyond initial contribution logs

If you are not an NGIS PTE LTD employee or authorized contractor, please contact info@ng-is.com before contributing.

## Contribution Process

### 1. Report Bugs

Found a bug? Please include:

- Clear description of the issue
- Steps to reproduce
- Expected behavior vs. actual behavior
- Device configuration (XIAO ESP32S3 variant, display type, etc.)
- Serial output or error messages (if applicable)
- Environment (Arduino IDE version, PlatformIO version, OS)

### 2. Suggest Features

Feature suggestions should include:

- Clear use case and benefits
- Proposed implementation approach (if you have one)
- Potential impact on battery life or performance
- Alignment with Andon Mesh Vision ecosystem

### 3. Submit Code Changes

If you are an authorized contributor:

1. **Create a feature branch** from `main`:
   ```
   git checkout -b feature/your-feature-name
   ```

2. **Follow the coding style**:
   - Use 4-space indentation
   - Follow the existing module structure (one header + implementation per feature)
   - Add comprehensive comments explaining non-obvious logic
   - Include the proprietary copyright header on all new files

3. **Test thoroughly**:
   - Compile without warnings using PlatformIO
   - Test on actual hardware (XIAO ESP32S3 + SSD1309 display)
   - Verify UART communication and OTA configuration still work
   - Test with both USB power and battery power
   - Verify screensaver and deep sleep functionality
   - Check message persistence across power cycles

4. **Keep commits clean**:
   - One logical change per commit
   - Write clear, descriptive commit messages
   - Reference any related issues or features

5. **Submit a pull request**:
   - Describe what changes were made and why
   - List any new dependencies
   - Document any breaking changes
   - Include before/after test results if applicable

## Code Style Guidelines

### Naming Conventions

- **Files**: lowercase with underscores (e.g., `display.cpp`, `encoder.h`)
- **Classes**: CamelCase (e.g., `EncoderState`, `BuzzerState`)
- **Functions**: camelCase (e.g., `handleRotaryEncoder()`, `updateDisplay()`)
- **Variables**: camelCase (e.g., `messageCount`, `lastActivityTime`)
- **Constants**: UPPERCASE_WITH_UNDERSCORES (e.g., `MAX_MESSAGES`, `SCREENSAVER_TIMEOUT`)

### Comments

```cpp
// Single-line comment for brief explanations
int value = analogReadMilliVolts(A0);  // Inline comment on the right

/*
 * Multi-line comment for complex logic or module explanations.
 * Explain the "why" not just the "what".
 * Include any non-obvious state or timing requirements.
 */
```

### File Structure

```cpp
/*
 * ============================================================================
 * MESHWAVE PAGER - ANDON MESH VISION MOBILE EXTENSION
 * ============================================================================
 * 
 * PROPRIETARY SOFTWARE - ALL RIGHTS RESERVED
 * 
 * Copyright © 2024-2025 NGIS PTE LTD
 * Author: Christian Zeh (info@ng-is.com)
 * ...
 */

#include "module.h"
#include <SomeLibrary.h>

// ============================================================================
// MODULE CONSTANTS
// ============================================================================

#define SOME_TIMEOUT 1000

// ============================================================================
// GLOBAL VARIABLES
// ============================================================================

int globalState = 0;

// ============================================================================
// FUNCTION IMPLEMENTATIONS
// ============================================================================

void functionName() {
    // Implementation
}
```

## Performance Considerations

When modifying code, keep these constraints in mind:

- **Memory**: 8MB PSRAM and 8MB flash. Avoid large buffers or unnecessary copies.
- **Power**: Device runs on 18650 battery. Minimize active CPU time, use deep sleep where possible.
- **Timing**: Keep loop() responsive (target <50ms per iteration). Avoid blocking operations.
- **UART Baud**: 115200 baud means ~11-12 bytes per millisecond. Keep commands compact.

## Testing Checklist

Before submitting changes, verify:

- [ ] Code compiles without warnings
- [ ] All existing tests/functionality still works
- [ ] Display renders correctly in all states
- [ ] Encoder input responds smoothly
- [ ] Buzzer alarm sounds correct (or mutes correctly)
- [ ] OTA configuration commands work end-to-end
- [ ] Message persistence survives reboot
- [ ] Screensaver activates and wakes properly
- [ ] Device boots successfully on battery power
- [ ] Serial communication remains stable

## Documentation

If your changes affect user-facing functionality:

1. Update README.md with new features or configuration parameters
2. Document new OTA commands in the "Configuration Command Format" section
3. Add comments to code explaining new algorithms or states
4. Update relevant state machine diagrams if applicable

## Questions?

For technical questions, implementation guidance, or authorization to contribute:

**NGIS PTE LTD**  
Email: info@ng-is.com  
Contact: Christian Zeh

---

Thank you for helping improve the MeshWave Pager! 🔔