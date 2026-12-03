# FreshTrack — Hardware Wiring Guide

## NodeMCU ESP8266 CH340 Pin Configuration

All components connect to the NodeMCU using the following pin assignments. Ensure a common ground (GND) is shared by all components.

### OLED Display (SSD1306 128x64)

| Component | NodeMCU Pin | GPIO | I2C Role |
|-----------|------------|------|----------|
| GND | GND | — | Ground |
| VCC | 3V3 | — | 3.3V Power |
| SCL | D1 | GPIO5 | I2C Clock |
| SDA | D2 | GPIO4 | I2C Data |

**Default I2C Address:** 0x3C

**Verification:** Use an I2C scanner sketch to confirm the display address. If the display doesn't appear, verify:
- Address matches 0x3C (or adjust `OLED_I2C_ADDRESS` in config.h)
- Power supply is stable (use 3.3V from NodeMCU)
- Wiring is secure and connections are correct

### DHT11 Temperature/Humidity Sensor

| Component | NodeMCU Pin | GPIO | Signal |
|-----------|------------|------|--------|
| GND | GND | — | Ground |
| VCC | 3V3 | — | 3.3V Power |
| DATA | D5 | GPIO14 | Serial Data |

**Notes:**
- DHT11 requires a 10kΩ pull-up resistor between DATA and VCC (usually built-in on modules)
- Reading interval is ~5 seconds to avoid overheating the sensor
- Invalid readings are gracefully handled; the sensor state is updated only on successful reads

### LEDs with Current-Limiting Resistors

Use **330Ω resistors** in series with each LED (bare 3-5mm LEDs). Connect the resistor between the GPIO pin and the LED anode (+), and the LED cathode (-) to GND.

| LED | NodeMCU Pin | GPIO | Circuit |
|-----|------------|------|---------|
| Red | D7 | GPIO13 | GPIO13 → 330Ω resistor → LED anode → LED cathode → GND |
| Green | D0 | GPIO16 | GPIO16 → 330Ω resistor → LED anode → LED cathode → GND |
| Blue | D4 | GPIO2 | GPIO2 → 330Ω resistor → LED anode → LED cathode → GND |
| White | D8 | GPIO15 | GPIO15 → 330Ω resistor → LED anode → LED cathode → GND |

**Boot-Strapping Notes:**
- **GPIO2 (Blue LED)** and **GPIO15 (White LED)** are boot-strapping pins. They must have correct logic levels at startup.
- Blue LED (GPIO2): Should be HIGH or floating at boot. The firmware initializes it as an output set to LOW/HIGH depending on the state.
- White LED (GPIO15): Must not be pulled HIGH during boot. Drive it LOW initially, or allow it to float. The firmware handles this by setting it LOW on startup and toggling it only via the alert manager.
- If the ESP8266 fails to boot consistently, disable these LEDs in config.h:
  ```c
  #define ENABLE_LED_BLUE 0
  #define ENABLE_LED_WHITE 0
  ```

### Buzzer

| Component | NodeMCU Pin | GPIO | Signal |
|-----------|------------|------|--------|
| GND | GND | — | Ground |
| Positive | D6 | GPIO12 | Signal (PWM or digital) |

**Safety Considerations:**
- An active buzzer draws 10–30 mA depending on model. GPIO pins are rated for ≤12 mA.
- **For passive buzzers:** Use a NPN transistor (2N3904) as a driver:
  - Base → D6 (through 10kΩ resistor)
  - Collector → Buzzer positive
  - Emitter → GND
  - Buzzer negative → 5V (or regulated power)
- **For active buzzers:** Direct connection is acceptable if current ≤ 12 mA. Test before full deployment.
- **If in doubt:** Disable the buzzer in config.h:
  ```c
  #define BUZZER_ENABLED false
  ```

### Power and Ground

- **GND connections:** Tie all component GND pins together to the NodeMCU GND pin(s).
- **Power supply:** Use a stable USB power source (5V, ≥ 1A) connected to the NodeMCU micro-USB port.
- Avoid using breadboard power rails if components draw more than 500 mA total.

## Full Schematic Summary

```
NodeMCU ESP8266
├── 3V3 (3.3V power) → {OLED VCC, DHT11 VCC}
├── GND → {OLED GND, DHT11 GND, LED cathodes, Buzzer GND}
├── D1 (GPIO5) → OLED SCL (I2C)
├── D2 (GPIO4) → OLED SDA (I2C)
├── D5 (GPIO14) → DHT11 DATA
├── D6 (GPIO12) → Buzzer positive (via driver if needed)
├── D7 (GPIO13) → {330Ω resistor → Red LED anode}
├── D0 (GPIO16) → {330Ω resistor → Green LED anode}
├── D4 (GPIO2) → {330Ω resistor → Blue LED anode}
└── D8 (GPIO15) → {330Ω resistor → White LED anode}
```

## Testing the Connections

1. **OLED Test:** Upload firmware and check serial output. If the display doesn't show, verify I2C address.
2. **DHT11 Test:** Monitor serial output. You should see temperature and humidity readings every 5 seconds.
3. **LED Test:** Watch the LEDs during startup and operation. Red/Green/Blue should respond to inventory status. White should blink during Wi-Fi connection phases.
4. **Buzzer Test:** Use the dashboard "Test Buzzer" button. You should hear 2 beeps if the buzzer is functional.
5. **Wi-Fi & mDNS:** Connect to the same Wi-Fi network. Access http://freshtrack.local or the ESP8266's IP address from your browser.

## Troubleshooting

### ESP8266 Won't Boot
- Check GPIO2 and GPIO15 wiring. Remove LEDs from these pins if issues persist.
- Ensure USB power supply is stable and provides ≥500 mA.
- Try a different USB cable.

### OLED Display Blank
- Verify I2C address with an I2C scanner sketch.
- Check power supply to the display (should be 3.3V).
- Confirm SCL/SDA wiring.

### DHT11 Not Responding
- Check the DATA pin wiring.
- Ensure the 10kΩ pull-up resistor is in place (usually on the module).
- Try moving the sensor away from heat sources (the sensor can self-heat).

### Buzzer Not Working
- Verify GPIO12 wiring.
- Check if the buzzer is active or passive.
- If using a passive buzzer, ensure a transistor driver is in place.
- Test with the dashboard button; the buzzer may also be muted via settings.

### LEDs Always On/Off
- Check resistor values (should be 330Ω).
- Verify LED polarity (anode to resistor, cathode to GND).
- For GPIO2/GPIO15, check the firmware boot logic.
