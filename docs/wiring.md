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

### Onboard Button (FLASH Button)

| Component | NodeMCU Pin | GPIO | Signal |
|-----------|------------|------|--------|
| FLASH Button | D3 | GPIO0 | Active LOW |

**Usage:**
- **No external wiring required!** The button is built into the NodeMCU board.
- Located near the USB port on the board (usually labeled "FLASH" or "Boot")
- Used for item selection while the device is running
- **Active LOW:** Button pulls GPIO0 to ground when pressed
- **Internal pullup:** Already enabled in firmware via `INPUT_PULLUP`
- Each press cycles through food items and triggers buzzer feedback

**Debouncing:**
- Hardware debounce: 20ms
- Software debounce: 300ms between consecutive presses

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
├── GND → {OLED GND, DHT11 GND, Buzzer GND}
├── D1 (GPIO5) → OLED SCL (I2C)
├── D2 (GPIO4) → OLED SDA (I2C)
├── D3 (GPIO0) → FLASH Button (onboard, no wiring needed)
├── D5 (GPIO14) → DHT11 DATA
└── D6 (GPIO12) → Buzzer positive (via driver if needed)
```

**LEDs:** Removed (GPIO13, GPIO16, GPIO2, GPIO15 no longer used)

## Testing the Connections

1. **OLED Test:** Upload firmware and check serial output. If the display doesn't show, verify I2C address.
2. **DHT11 Test:** Monitor serial output. You should see temperature and humidity readings every 5 seconds.
3. **Button Test:** Press the FLASH button on the NodeMCU board. You should hear a buzzer beep and see the OLED display the selected item screen.
4. **Buzzer Test:** Use the dashboard "Test Buzzer" button or press the FLASH button to trigger buzzer feedback. You should hear beeps.
5. **Wi-Fi & mDNS:** Connect to the same Wi-Fi network. Access http://freshtrack.local or the ESP8266's IP address from your browser.

## Troubleshooting

### ESP8266 Won't Boot
- Ensure USB power supply is stable and provides ≥500 mA.
- Try a different USB cable.
- Check that no GPIO pins are shorted to ground.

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

### Button Not Responding
- Ensure the FLASH button on the board is accessible and not stuck.
- Check firmware serial output to verify button presses are being detected.
- If GPIO0 is damaged, the device may not respond to button presses.
