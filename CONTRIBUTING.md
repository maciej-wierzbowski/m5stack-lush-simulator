# Contributing to LVS-Lush Simulator

First off, thank you for considering contributing to LVS-Lush Simulator! It's people like you that make this project better for everyone.

## Code of Conduct

This project adheres to a code of conduct that expects all contributors to:
- Be respectful and inclusive
- Focus on constructive feedback
- Respect privacy and consent considerations
- Use the project responsibly and ethically

## How Can I Contribute?

### Reporting Bugs

Before creating bug reports, please check the existing issues to avoid duplicates. When you create a bug report, include as many details as possible:

- **Use a clear and descriptive title**
- **Describe the exact steps to reproduce the problem**
- **Provide specific examples** - Include code snippets, serial monitor output, etc.
- **Describe the behavior you observed** and explain what you expected
- **Include hardware details** - M5Stack Atom Echo version, power supply, etc.
- **Include software details** - Arduino IDE version, ESP32 board package version, library versions

### Suggesting Enhancements

Enhancement suggestions are tracked as GitHub issues. When creating an enhancement suggestion:

- **Use a clear and descriptive title**
- **Provide a detailed description** of the suggested enhancement
- **Explain why this enhancement would be useful** to most users
- **List some examples** of how the enhancement would be used
- **Include code examples** if applicable

### Pull Requests

- Fill in the pull request template
- Follow the code style guidelines below
- Include comments in your code
- Update documentation as needed
- Test your changes on real hardware before submitting
- Keep pull requests focused - one feature/fix per PR

## Code Style Guidelines

### General Principles

1. **Clarity over cleverness** - Write code that's easy to understand
2. **Comment in English** - For international collaboration
3. **Use descriptive names** - Variables, functions, and constants should be self-explanatory
4. **Avoid magic numbers** - Use named constants instead
5. **Handle errors gracefully** - Check return values and handle edge cases

### Naming Conventions

```cpp
// Constants - UPPER_CASE_WITH_UNDERSCORES
#define MAX_MOTOR_LEVEL 20
const uint8_t BATTERY_DRAIN_RATE = 1;

// Variables - camelCase
uint8_t motorLevel = 0;
bool deviceConnected = false;
unsigned long lastBatteryUpdate = 0;

// Functions - camelCase
void setVibrationSound(uint8_t level);
String processCommand(String cmd);

// Classes - PascalCase
class ServerCallbacks : public BLEServerCallbacks {
    // ...
};

// Enums - PascalCase for type, UPPER_CASE for values
enum DebugLevel {
    DEBUG_NONE = 0,
    DEBUG_ERROR = 1,
    DEBUG_INFO = 2
};
```

### Code Formatting

```cpp
// Use spaces, not tabs (4 spaces per indent level)
void exampleFunction() {
    if (condition) {
        doSomething();
    }
}

// Braces on same line for functions and control structures
void functionName() {
    // function body
}

if (condition) {
    // code
} else {
    // code
}

// Space after keywords, no space after function names
if (condition)     // Good
if(condition)      // Bad

functionName()     // Good
functionName ()    // Bad

// Align assignments when it improves readability
const RGBColor COLOR_IDLE        = {0, 0, 50};
const RGBColor COLOR_ADVERTISING = {0, 50, 0};
const RGBColor COLOR_CONNECTED   = {50, 0, 50};
```

### Comments

```cpp
// Use // for single-line comments
// Multiple single-line comments for longer explanations
// are preferred over /* */ blocks

// Section headers use this format:
// ============== SECTION NAME ==============

// Function comments explain what and why, not how (code shows how)
// Set vibration sound based on motor level
// This modulates frequency and volume for realistic simulation
void setVibrationSound(uint8_t level) {
    // Implementation...
}

// Inline comments explain non-obvious decisions
motorLevel = constrain(level, 0, 20);  // Lovense protocol max is 20

// TODO comments for future improvements
// TODO: Implement pattern interpolation for smoother transitions
```

### Error Handling

```cpp
// Always check for null pointers
if (pTxCharacteristic != nullptr) {
    pTxCharacteristic->setValue(response.c_str());
    pTxCharacteristic->notify();
} else {
    Serial.println("[ERROR] TX characteristic not initialized");
}

// Validate inputs
if (level < 0 || level > 20) {
    Serial.printf("[ERROR] Invalid motor level: %d\n", level);
    return;
}

// Log errors meaningfully
if (!M5.Speaker.begin()) {
    Serial.println("[ERROR] Failed to initialize speaker - audio disabled");
    audioEnabled = false;
}
```

### Serial Output Format

Use consistent tags for serial output:

```cpp
Serial.println("[BLE] Message");    // BLE related
Serial.println("[CMD] Message");    // Command processing
Serial.println("[AUDIO] Message");  // Audio system
Serial.println("[TX] Message");     // Transmission
Serial.println("[RX] Message");     // Reception
Serial.println("[SYS] Message");    // System messages
Serial.println("[ERROR] Message");  // Errors
Serial.println("[WARN] Message");   // Warnings
Serial.println("[DEBUG] Message");  // Debug info
```

## Testing Requirements

Before submitting a pull request:

1. **Hardware Testing**
   - Test on actual M5Stack Atom Echo hardware
   - Verify BLE advertisement appears in scan
   - Test connection from at least one app
   - Verify audio output works
   - Check LED indicators function correctly
   - Test button controls

2. **Compilation Testing**
   - Compile without warnings in Arduino IDE
   - Test with latest ESP32 board package
   - Verify all libraries are properly included
   - Check memory usage is reasonable

3. **Functionality Testing**
   - Test all modified commands
   - Verify no regression in existing features
   - Test edge cases (max/min values, invalid inputs)
   - Check error handling works

4. **Documentation**
   - Update README if needed
   - Add inline comments for complex logic
   - Update changelog if applicable

## Development Setup

### Required Tools

1. **Arduino IDE 2.0+** or **PlatformIO**
2. **ESP32 Board Package** (latest stable)
3. **M5Unified Library** (via Library Manager)
4. **M5Stack Atom Echo** hardware
5. **USB-C Cable** (data capable)

### Recommended Tools

- **Serial Monitor** (built-in or external like PuTTY)
- **BLE Scanner App** (nRF Connect, LightBlue, etc.)
- **Git** for version control
- **VS Code** with Arduino/PlatformIO extensions

### Build Instructions

```bash
# Clone repository
git clone https://github.com/maciej-wierzbowski/m5stack-lush-simulator.git
cd m5stack-lush-simulator

# Create feature branch
git checkout -b feature/my-new-feature

# Make changes...

# Test compilation
# (Use Arduino IDE or platformio run)

# Upload to hardware
# (Arduino IDE Upload button or platformio run --target upload)

# Test thoroughly...

# Commit changes
git add .
git commit -m "Add detailed description of changes"

# Push to your fork
git push origin feature/my-new-feature

# Create Pull Request on GitHub
```

## Project Structure

```
m5stack-lush-simulator/
├── m5stack_lush_simulator.ino  # Main sketch
├── ci.json                      # Build configuration
├── README.md                    # Documentation
├── LICENSE                      # MIT License
├── CONTRIBUTING.md              # This file
├── RECOMMENDATIONS.md           # Code review notes
└── examples/                    # Example code (if added)
    ├── basic_connection.md
    └── custom_patterns.md
```

## Areas Needing Contribution

We especially welcome contributions in these areas:

### High Priority
- [ ] English translation of all Polish comments
- [ ] Additional error handling
- [ ] Watchdog timer implementation
- [ ] Input validation improvements
- [ ] Battery drain simulation

### Medium Priority
- [ ] Pattern playback engine
- [ ] Configuration persistence (EEPROM)
- [ ] Volume control via button
- [ ] Web configuration interface
- [ ] Enhanced logging

### Documentation
- [ ] Example connection guides for popular apps
- [ ] Troubleshooting guide
- [ ] Pattern creation tutorial
- [ ] Video demonstration
- [ ] Hardware assembly guide (if extensions added)

### Testing
- [ ] Unit tests (if framework added)
- [ ] Compatibility testing with various apps
- [ ] Long-duration stability testing
- [ ] Memory leak detection
- [ ] Performance benchmarking

## Questions?

Feel free to:
- Open an issue with the "question" label
- Start a discussion in GitHub Discussions
- Check existing issues for similar questions

## Recognition

Contributors will be acknowledged in:
- README.md contributors section
- Release notes for significant contributions
- GitHub's contributor graph

Thank you for contributing to making this project better! 🎉

---

**Note:** This is an educational project. Please ensure all contributions maintain the educational and research focus while respecting ethical considerations around device simulation.
