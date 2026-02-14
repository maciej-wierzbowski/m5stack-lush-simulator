# LVS-Lush Simulator for M5Stack Atom Echo

A Bluetooth Low Energy (BLE) simulator for Lovense Lush devices, running on M5Stack Atom Echo hardware. This project emulates the Lovense protocol and provides audio-visual feedback through the built-in speaker and RGB LED.

## ⚠️ Disclaimer

**This project is for educational and research purposes only.** It demonstrates BLE protocol implementation and hardware interaction. The author is not responsible for any misuse of this software. Please use responsibly and respect privacy and consent in all applications.

## Features

- 🔵 **BLE Advertisement** - Broadcasts as "LVS-Lush001" compatible with Lovense protocol
- 🔊 **Audio Feedback** - Simulates vibration through speaker with frequency modulation
- 💡 **Visual Feedback** - RGB LED status indicators (idle, advertising, connected, active)
- 📱 **Protocol Support** - Implements Lovense command set including:
  - Device information (DeviceType, Battery, Status)
  - Vibration control (Vibrate, Preset)
  - Pattern control (SetPatten, StartMove, StopMove)
  - Configuration commands (Light, GetLevel, etc.)
- 🎮 **Physical Controls** - Button for battery simulation and audio testing
- 🔐 **No Pairing Required** - Connects without PIN authentication

## Hardware Requirements

- **M5Stack Atom Echo** (ESP32-PICO based)
  - Built-in RGB LED (WS2812)
  - Built-in speaker (I2S)
  - Built-in button
  - BLE capability

## Software Requirements

### Arduino IDE Setup

1. **Arduino IDE** 2.0 or newer
2. **ESP32 Board Support**
   - Add to Board Manager URLs: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
   - Install "esp32" by Espressif Systems

3. **Required Libraries** (install via Library Manager):
   - `M5Unified` (by M5Stack)
   - `ESP32 BLE Arduino` (included with ESP32 board package)

### PlatformIO Setup (Alternative)

If using PlatformIO, add to `platformio.ini`:

```ini
[env:m5stack-atom]
platform = espressif32
board = m5stack-atom
framework = arduino
lib_deps = 
    m5stack/M5Unified@^0.1.0
build_flags = 
    -DCONFIG_SOC_I2S_SUPPORTED=y
    -DCONFIG_I2S_ENABLE_LEGACY=1
    -DCONFIG_I2S_ENABLE_NEW=0
    -DCONFIG_MAIN_TASK_STACK_SIZE=8192
```

## Installation

1. **Clone the repository:**
   ```bash
   git clone https://github.com/maciej-wierzbowski/m5stack-lush-simulator.git
   cd m5stack-lush-simulator
   ```

2. **Open in Arduino IDE:**
   - Open `m5stack_lush_simulator.ino`
   - Select board: **Tools → Board → ESP32 Arduino → M5Stack-ATOM**
   - Select port: **Tools → Port → [Your COM/USB port]**

3. **Configure settings (optional):**
   Edit these constants in the code:
   ```cpp
   #define DEVICE_NAME       "LVS-Lush001"      // BLE device name
   #define FIRMWARE_VERSION  "1.2.0"            // Version
   #define DEVICE_TYPE       "P"                // P = Lush
   ```

4. **Upload:**
   - Click **Upload** button or Ctrl+U
   - Wait for compilation and upload to complete

## Usage

### Initial Startup

1. Power on the M5Stack Atom Echo
2. Serial output will show initialization:
   ```
   ========================================
      LVS-Lush Simulator v1.2.0
      M5Stack Atom Echo (M5Unified)
      + Audio Vibration Feedback
   ========================================
   ```
3. LED will glow **green** when advertising

### LED Status Indicators

| Color | Status |
|-------|--------|
| 🔵 Blue | Idle/Ready |
| 🟢 Green | Advertising (waiting for connection) |
| 🟣 Purple | Connected |
| 🔴 Red (pulsing) | Active vibration |

### Button Controls

- **Short press** - Cycle battery level (100% → 90% → ... → 10% → 100%)
- **Long press (>1s)** - Test audio vibration levels (cycles: 0, 5, 10, 15, 20)

### Connecting from Apps

1. Enable Bluetooth on your device
2. Open Lovense-compatible application
3. Scan for devices
4. Select "LVS-Lush001"
5. Connection established (no PIN required)

### Serial Monitor

Open Serial Monitor at **115200 baud** to see:
- BLE connection status
- Received commands
- Motor/vibration levels
- Debug information

Example output:
```
[BLE] Client connected!
[RX] Received: Vibrate:15
[CMD] Command: Vibrate:15
[CMD] Vibrate level: 15
[AUDIO] Vibrations ON, level: 15, freq: ~200 Hz
[TX] Sending: OK;
```

## Supported Commands

### Information Commands

| Command | Response | Description |
|---------|----------|-------------|
| `DeviceType` | `Pxx:yy:zzzzzzzz;` | Returns device type, firmware, battery, ID |
| `Battery` | `100;` | Current battery level (0-100) |
| `Status` | `15;` | Current motor level (0-20) |
| `GetPatten` | `P:1234567890;` | Available patterns |

### Control Commands

| Command | Response | Description |
|---------|----------|-------------|
| `Vibrate:x` | `OK;` | Set vibration level (0-20) |
| `Preset:x` | `OK;` | Select preset pattern (1-4) |
| `StartMove:pattern` | `OK;` | Start pattern movement |
| `StopMove` | `OK;` | Stop current pattern |
| `PowerOff` | `OK;` | Simulated power off |

### Configuration Commands

| Command | Response | Description |
|---------|----------|-------------|
| `GetLevel` | `3;` | Get sensitivity level |
| `Light:x` | `OK;` | Set light state |
| `GetLight` | `1;` | Get light status |
| `GetBatch` | `000001;` | Get batch number |

## Technical Details

### BLE Services

The simulator implements two UUID sets for maximum compatibility:

**Primary Service:**
- Service UUID: `6e400001-b5a3-f393-e0a9-e50e24dcca9e`
- TX Characteristic: `6e400003-b5a3-f393-e0a9-e50e24dcca9e` (Notify)
- RX Characteristic: `6e400002-b5a3-f393-e0a9-e50e24dcca9e` (Write)

**Alternative Service:**
- Service UUID: `50300001-0024-4bd4-bbd5-a6920e4c5653`
- TX Characteristic: `50300003-0024-4bd4-bbd5-a6920e4c5653` (Notify)
- RX Characteristic: `50300002-0024-4bd4-bbd5-a6920e4c5653` (Write)

### Audio Implementation

- **Base Frequency:** 50 Hz + (level × 10 Hz)
- **Range:** 50-250 Hz
- **Volume:** Mapped from vibration level (0-20 → 64-255)
- **Method:** M5Unified Speaker API with `tone()` function

### Security Settings

- Authentication mode: `ESP_LE_AUTH_NO_BOND` (no pairing required)
- I/O Capability: `ESP_IO_CAP_NONE` (no input/output for PIN)
- TX Power: `ESP_PWR_LVL_P9` (maximum for better range)

## Configuration Notes

### I2S Configuration

The `ci.json` file contains required build flags for proper I2S operation:

```json
{
  "requires": [
    "CONFIG_SOC_I2S_SUPPORTED=y",
    "CONFIG_I2S_ENABLE_LEGACY=1",
    "CONFIG_I2S_ENABLE_NEW=0",
    "CONFIG_MAIN_TASK_STACK_SIZE=8192"
  ]
}
```

These ensure:
- I2S support is enabled (for speaker)
- Legacy I2S driver is used (M5Unified compatibility)
- Adequate stack size for BLE + Audio operations

## Troubleshooting

### Device Not Advertising

**Problem:** LED stays blue, no green advertising light

**Solutions:**
- Check Serial Monitor for error messages
- Verify ESP32 board package is installed correctly
- Try power cycle (unplug and replug USB)
- Ensure BLE is not disabled in your area settings

### Can't Connect from App

**Problem:** Device visible but connection fails

**Solutions:**
- Restart the M5Stack device
- Clear Bluetooth cache on your phone
- Ensure device name starts with "LVS-" or "LVS-Lush"
- Try different Lovense-compatible app
- Check if another device is already connected

### No Audio Output

**Problem:** LED shows activity but no sound

**Solutions:**
- Long-press button to test audio levels
- Check Serial Monitor for `[AUDIO] Vibrations ON` messages
- Verify M5Unified library version (should be 0.1.0+)
- Check I2S configuration flags in ci.json
- Volume might be too low - modify line: `M5.Speaker.setVolume(255);`

### Compilation Errors

**Problem:** Build fails with I2S or speaker errors

**Solutions:**
- Install M5Unified library via Library Manager
- Ensure ESP32 board package version is compatible (2.0.0+)
- Add build flags from ci.json to your build system
- Check that board is set to "M5Stack-ATOM"

### Serial Monitor Shows Gibberish

**Problem:** Unreadable characters in Serial Monitor

**Solutions:**
- Set baud rate to **115200**
- Press reset button on M5Stack after opening monitor
- Check USB cable quality (data lines must work)

## Advanced Customization

### Changing Device Name

Edit line 24:
```cpp
#define DEVICE_NAME "LVS-YourName001"
```
Note: Keep "LVS-" prefix for compatibility

### Adjusting Audio Frequencies

Edit lines 325-326:
```cpp
uint16_t baseFreq = 50 + (audioLevel * 10);  // 50-250 Hz
```

For deeper bass: `30 + (audioLevel * 8)` → 30-190 Hz
For higher pitch: `100 + (audioLevel * 15)` → 100-400 Hz

### Custom LED Colors

Modify the color constants (lines 55-58):
```cpp
const RGBColor COLOR_IDLE = {0, 0, 50};        // RGB values
const RGBColor COLOR_ADVERTISING = {0, 50, 0};
const RGBColor COLOR_CONNECTED = {50, 0, 50};
const RGBColor COLOR_ACTIVE = {50, 0, 0};
```

### Battery Drain Simulation

To simulate gradual battery drain, add to `loop()`:
```cpp
static unsigned long lastBatteryUpdate = 0;
if (millis() - lastBatteryUpdate > 60000) {  // Every minute
    if (batteryLevel > 0) batteryLevel--;
    lastBatteryUpdate = millis();
}
```

## Performance Considerations

- **BLE Range:** ~10-30 meters in open space
- **Connection Latency:** ~50-100ms typical
- **Audio Latency:** ~10-20ms from command to sound
- **Power Consumption:** ~80-120mA active (USB powered)
- **Memory Usage:** ~60-70% of available RAM
- **CPU Usage:** ~30-40% with active vibration + BLE

## Privacy & Security

⚠️ **Important Security Notes:**

- This device broadcasts openly and accepts connections without authentication
- Anyone in BLE range can see and potentially connect
- Commands are transmitted in plain text over BLE
- No encryption is implemented in the current version
- Consider the environment when using this device
- Be aware that BLE signals can be intercepted

**For Enhanced Privacy:**
- Use in controlled environments only
- Consider implementing PIN pairing if needed
- Monitor Serial output to see who connects
- Power off when not in use

## Known Limitations

- Only simulates vibration patterns, no actual haptic feedback
- Battery level is simulated (always reports 100% unless manually changed)
- Pattern commands are acknowledged but not executed
- No persistent storage (settings reset on reboot)
- Single client connection supported
- Audio might not perfectly replicate physical vibration

## Future Enhancements

Potential improvements and features:

- [ ] Multiple device simulation (daisy-chaining)
- [ ] Persistent settings via EEPROM/Preferences
- [ ] Web configuration interface (via WiFi)
- [ ] Data logging to SD card
- [ ] Enhanced pattern playback engine
- [ ] Battery simulation with automatic drain
- [ ] OLED display integration for status
- [ ] OTA (Over-The-Air) firmware updates
- [ ] Encryption support
- [ ] Multi-client connections

## Contributing

Contributions are welcome! Please:

1. Fork the repository
2. Create a feature branch (`git checkout -b feature/AmazingFeature`)
3. Commit your changes (`git commit -m 'Add some AmazingFeature'`)
4. Push to the branch (`git push origin feature/AmazingFeature`)
5. Open a Pull Request

### Code Style

- Use clear, descriptive variable names
- Comment in English for international collaboration
- Follow existing code structure
- Test thoroughly on real hardware before submitting

## License

MIT License - see [LICENSE](LICENSE) file for details.

## Author

[Maciej Wierzbowski] - [maciek.wierzbowski@gmail.com]

## Support

- **Issues:** [GitHub Issues](https://github.com/maciej-wierzbowski/m5stack-lush-simulator/issues)
- **Discussions:** [GitHub Discussions](https://github.com/maciej-wierzbowski/m5stack-lush-simulator/discussions)

## Credits

- **M5Stack** for the M5Unified library and Atom Echo hardware
- **Espressif** for the ESP32 platform and BLE stack
- Lovense protocol research from community documentation

## Changelog

### v1.2.0 (Current)
- Audio vibration feedback via speaker
- Improved LED visual feedback with pulsing
- Button controls for testing
- Enhanced command processing
- Dual UUID service support

### v1.0.0
- Initial release
- Basic BLE advertisement
- Core Lovense protocol implementation
- LED status indicators

## Contact & Support

- **Issues:** Please use GitHub Issues for bug reports and feature requests
- **Discussions:** Use GitHub Discussions for questions and community support
- **Security:** For security concerns, please contact privately before public disclosure

## Acknowledgments

This project is created for educational purposes to understand:
- BLE protocol implementation on ESP32
- M5Stack hardware capabilities
- Audio generation on embedded systems
- Real-time hardware control systems

---

**Made with ❤️ for the maker community**

*Last updated: February 2026*
