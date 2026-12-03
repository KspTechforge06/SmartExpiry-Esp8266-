# AGENTRULE.md — FreshTrack Development Rules

## Project Overview

**FreshTrack** is an IoT-based Smart Food Expiry Reminder and Inventory Management System
running entirely on an **ESP8266 NodeMCU CH340**. The system hosts a full web application and
backend on a local Wi-Fi network. No cloud, external server, or additional compute device is used.

---

## Strict Hardware Constraints

**Available hardware (use only these):**

| Component             | NodeMCU Pin | GPIO  |
|-----------------------|-------------|-------|
| OLED SDA              | D2          | GPIO4 |
| OLED SCL              | D1          | GPIO5 |
| DHT11 DATA            | D5          | GPIO14|
| Buzzer                | D6          | GPIO12|
| Red LED               | D7          | GPIO13|
| Green LED             | D0          | GPIO16|
| Blue LED              | D4          | GPIO2 |
| White LED             | D8          | GPIO15|

**Do NOT introduce or reference:**
- DS3231 RTC module or RTClib
- Raspberry Pi, Arduino Uno, ESP32
- SD card or external storage modules
- Physical push buttons
- Additional sensors beyond those listed
- Ultrasonic sensor for core functionality

**Safety notes:**
- GPIO2 (Blue LED) and GPIO15 (White LED) are boot-strapping pins. These LEDs must not pull
  these pins to incorrect logic levels at boot. Use appropriate resistor values or conditionally
  disable these LEDs if boot stability issues occur.
- Verify buzzer voltage and current before connecting directly to GPIO. If a transistor driver
  is unavailable and direct drive exceeds safe limits, disable the buzzer rather than risk damage.
- Use current-limiting resistors for all bare LEDs.
- All components share a common GND.
- OLED and DHT11 operate on 3.3V logic.

---

## Technology Stack

**Firmware (Arduino C++):**
- ESP8266 Arduino Core
- ESP8266WiFi, ESP8266WebServer, ESP8266mDNS
- ArduinoJson (v7.x)
- LittleFS
- Adafruit GFX + Adafruit SSD1306
- DHT Sensor Library + Adafruit Unified Sensor
- Wire (I2C)
- Standard C/C++ time functions + ESP8266 NTP (configTime)

**Frontend:**
- HTML5, CSS3, Vanilla JavaScript, Fetch API
- Inline SVG icons, Native SVG/Canvas charts
- **NO** React, Vue, Angular, Node.js, Firebase, MongoDB, MySQL
- **NO** external CDNs, web fonts, or JavaScript libraries
- All files served from LittleFS

---

## Coding Standards

1. **Non-blocking only**: Use `millis()` for all timed tasks. Never use `delay()` in production
   code paths that block the web server or main loop.
2. **Memory discipline**:
   - Avoid excessive `String` allocations; prefer `const char*` and `F()` macros.
   - Use `ArduinoJson` with pre-sized `JsonDocument` to control stack usage.
   - Monitor free heap; log warnings when heap drops below 8 KB.
   - Cap inventory at 50 items. Reject additions beyond this limit.
3. **LittleFS writes**:
   - Write to a `.tmp` file first, then rename, to reduce corruption risk.
   - Never write flash every second; batch writes on meaningful state changes only.
   - Cap notifications at 100 and history at 200 records.
4. **Input validation**: Validate all incoming JSON on the firmware side. Reject invalid dates,
   oversized strings (name ≤ 64 chars, notes ≤ 256 chars), and out-of-range numerics.
5. **Const strings in PROGMEM**: Use `F()` macro for literal strings in Serial/OLED output.
6. **Error handling**: Every LittleFS open/read/write call must check for failure and log it.
7. **Function size**: Keep functions focused and short. Prefer helper functions over monolithic code.
8. **Headers**: All module interfaces declared in `include/`. Implementation in `src/`.
9. **Configuration**: All pin numbers, thresholds, and tunable constants go in `include/config.h`.
   Never hardcode them elsewhere.
10. **No secrets in code**: Never hardcode Wi-Fi SSID/password in source files committed to Git.

---

## Security Requirements

- Dashboard authentication required for inventory modifications and device settings.
- Access point mode must be password-protected.
- Never return saved Wi-Fi passwords through API responses.
- Validate and sanitize all incoming JSON fields.
- Escape user-provided text before HTML rendering (frontend responsibility).
- Prevent XSS: reject input containing `<`, `>`, `"`, `'`, `&` in name/notes unless properly escaped.
- Restrict LittleFS access to whitelisted paths; prevent directory traversal.
- Limit request body sizes (≤ 4096 bytes for inventory, ≤ 512 bytes for settings).
- Basic rate limiting on write endpoints.
- System runs on a trusted private local network only. Document that HTTP is unencrypted.

---

## Testing Requirements

- Create mock unit tests in `test/test_expiry/` and `test/test_inventory/`.
- Tests must cover: CRUD, expiry calculations, leap years, midnight transitions, duplicate alerts,
  invalid dates, storage failure simulation.
- Do NOT claim physical hardware tests have passed unless they have been physically performed.
- Do NOT invent sensor readings or compilation results.
- Always compile firmware after significant changes and log the result.

---

## Project Architecture

```
Phone/Laptop → Local Wi-Fi → ESP8266
                                 ├── HTTP Web Server (port 80, LittleFS files)
                                 ├── REST API (ArduinoJson, ESP8266WebServer)
                                 ├── Food Inventory Manager (CRUD, LittleFS)
                                 ├── Expiry Monitoring Engine (60s check cycle)
                                 ├── LittleFS Database (JSON files)
                                 ├── NTP / Browser Time Manager
                                 ├── Notification Manager
                                 ├── DHT11 Sensor (5s read cycle)
                                 ├── OLED Display (5s rotation cycle)
                                 ├── Buzzer (non-blocking patterns)
                                 └── Status LEDs (non-blocking)
```

---

## Rules for Agents

1. Read `AGENTRULE.md` and `AGENTLOG.md` before continuing existing development.
2. Do NOT introduce RTC libraries, additional hardware, or new external dependencies.
3. Do NOT unnecessarily rewrite working, tested modules.
4. Compile firmware after every significant change. Fix all errors before moving to the next phase.
5. Update `AGENTLOG.md` after every significant task.
6. Do NOT invent test results, sensor readings, or compilation outputs.
7. Do NOT hardcode personal Wi-Fi credentials anywhere.
8. Do NOT block the main loop. All tasks must be non-blocking.
9. Do NOT write flash on every loop iteration.
10. Do NOT exceed the 50-item inventory cap without explicit memory testing.
11. ALWAYS use a `.tmp` write strategy for LittleFS files.
12. ALWAYS validate JSON inputs server-side, regardless of frontend validation.
