# FreshTrack — Troubleshooting Guide

## Common Issues & Solutions

### ESP8266 Fails to Boot

**Symptoms:**
- Device doesn't start after power-on
- Serial monitor shows no output
- LED doesn't blink, dashboard unreachable

**Causes:**
1. GPIO2 or GPIO15 wiring issue (boot-strapping pins)
2. Unstable power supply
3. Corrupted firmware flash

**Solutions:**

1. **Check GPIO2/GPIO15 wiring:**
   - GPIO2 (Blue LED, D4): Must not be pulled LOW at boot
   - GPIO15 (White LED, D8): Must not be pulled HIGH at boot
   - Remove these LEDs from the breadboard and test

   ```cpp
   // If problems persist, disable these LEDs in include/config.h:
   #define ENABLE_LED_BLUE 0
   #define ENABLE_LED_WHITE 0
   ```

2. **Verify power supply:**
   - Use a USB power supply rated for ≥500 mA
   - Try a different USB cable
   - Avoid connecting LEDs/buzzer directly until after boot testing

3. **Erase and reflash:**
   ```bash
   pio run --target erase
   pio run --target upload
   pio run --target uploadfs
   ```

4. **Check serial connection:**
   - Verify CH340 driver is installed
   - Try a different USB port

---

### OLED Display Blank or No Text

**Symptoms:**
- Display powers on (backlight visible) but shows nothing
- No visible text on startup or during operation
- Dashboard works but OLED is dark

**Causes:**
1. I2C address mismatch
2. SDA/SCL wiring reversed or loose
3. Display not powered or insufficient voltage

**Solutions:**

1. **Verify I2C address:**
   - Most SSD1306 displays use address 0x3C
   - Some use 0x3D
   - Create a simple I2C scanner sketch:

   ```cpp
   #include <Wire.h>
   
   void setup() {
     Serial.begin(115200);
     Wire.begin(4, 5); // SDA=GPIO4 (D2), SCL=GPIO5 (D1)
     delay(2000);
     
     for (byte i = 1; i < 127; i++) {
       Wire.beginTransmission(i);
       if (Wire.endTransmission() == 0) {
         Serial.printf("I2C device found at 0x%02X\n", i);
       }
     }
   }
   
   void loop() { delay(10000); }
   ```

   - If the scanner finds a device, update `include/config.h`:
     ```cpp
     #define OLED_I2C_ADDRESS 0x3C  // or 0x3D
     ```

2. **Check wiring:**
   - SDA (data) → D2 (GPIO4)
   - SCL (clock) → D1 (GPIO5)
   - Both wires should be secure with no loose connections
   - Swap SDA/SCL and retry (in case labels are reversed)

3. **Verify power:**
   - Display should show 3.3V between VCC and GND
   - Use a multimeter if unsure
   - If voltage is below 3.0V, check the ESP8266's 3V3 pin or use an external regulator

4. **Recompile and upload:**
   ```bash
   pio run
   pio run --target upload
   pio device monitor -b 115200
   ```

   - Watch the serial output for display initialization messages

---

### DHT11 Sensor Not Responding

**Symptoms:**
- Serial output shows "DHT read error"
- Dashboard displays "Sensor: FAIL"
- No temperature or humidity readings

**Causes:**
1. DATA pin wiring incorrect
2. Missing or faulty pull-up resistor
3. Sensor damaged or not powered
4. Sensor self-heating (overcurrent)

**Solutions:**

1. **Verify wiring:**
   - DATA pin → D5 (GPIO14)
   - Ensure the wire is connected directly to the sensor's DATA pin (not through a resistor network)

2. **Check pull-up resistor:**
   - Most DHT11 modules have a built-in 10kΩ pull-up
   - If using a bare sensor, add a 10kΩ resistor between DATA and VCC
   - Verify it's not damaged (use a multimeter: should show ~10kΩ between DATA and VCC)

3. **Power check:**
   - DHT11 should receive 3.3V–5.0V
   - Use a multimeter: should show 3.3V–5V between VCC and GND
   - If lower, the ESP8266's 3V3 pin may be overloaded

4. **Give the sensor space:**
   - DHT11 can self-heat if too close to other components
   - Move it away from the ESP8266 or other heat sources
   - Wait 10 seconds after power-on for the sensor to stabilize

5. **Force a read:**
   - In the dashboard, wait for the next 5-second sensor cycle
   - Or restart the device: `POST /api/restart`

6. **Replace the sensor:**
   - If the sensor still fails after the above steps, it may be damaged

---

### Dashboard Not Accessible

**Symptoms:**
- Browser cannot reach `http://freshtrack.local`
- Typing the IP address in browser doesn't work either
- "Failed to connect" or "Unable to reach server"

**Causes:**
1. Wi-Fi connection failed
2. mDNS not working
3. Device hasn't finished booting
4. Firewall or network isolation

**Solutions:**

1. **Wait for boot:**
   - Device takes 10–15 seconds to fully boot and connect to Wi-Fi
   - Wait 30 seconds and retry

2. **Check Wi-Fi connection:**
   - Use the OLED display to see Wi-Fi status and device IP
   - If OLED shows "Connecting WiFi..." after 20 seconds, the device enters AP mode
   - Look for AP SSID: "FreshTrack"

3. **Use direct IP address:**
   - Instead of `http://freshtrack.local`, use `http://<IP_ADDRESS>`
   - Find the IP from the OLED display (shown on "Network" screen)
   - E.g., `http://192.168.1.105`

4. **Connect to access point:**
   - If the device is not on your Wi-Fi (AP mode fallback):
   - Look for Wi-Fi network: "FreshTrack"
   - Password: "freshtrack123"
   - After connecting, open `http://192.168.4.1`

5. **Enable mDNS on network:**
   - Some networks disable mDNS by default
   - If your router or network doesn't support mDNS, use the direct IP address
   - Alternative: Set a static IP in the device's settings

6. **Check phone/computer same network:**
   - Ensure your browser device is on the same Wi-Fi network as the ESP8266
   - If on a different network, they cannot communicate

---

### Time Always Shows as Invalid

**Symptoms:**
- Dashboard shows "Time: INVALID"
- OLED displays "TIME NOT SYNCED" screen
- Expiry alerts don't trigger

**Causes:**
1. Wi-Fi not connected (NTP sync failed)
2. Browser sync not performed
3. NTP servers unreachable

**Solutions:**

1. **Ensure Wi-Fi is connected:**
   - Check OLED display for Wi-Fi status
   - If not connected, restart the device or move closer to the router

2. **Trigger browser time sync:**
   - Open the dashboard
   - Click "Device Settings" tab
   - Click "Sync Time" button
   - Wait for confirmation message

3. **Check NTP servers:**
   - If Wi-Fi is connected but NTP fails, the network may be blocking NTP
   - Try browser sync as a workaround
   - Or ask your network administrator to allow outbound traffic on port 123 (UDP)

4. **Manual sync via API:**
   ```bash
   curl -X POST http://freshtrack.local/api/time/sync \
     -H "Content-Type: application/json" \
     -d "{
       \"timestamp\": $(date +%s),
       \"timezoneOffsetMinutes\": 330
     }"
   ```

---

### Buzzer Not Producing Sound

**Symptoms:**
- "Test Buzzer" button in dashboard doesn't produce sound
- No alerts when food expires
- Buzzer may be hot to the touch

**Causes:**
1. GPIO12 wiring incorrect
2. Buzzer not powered or damaged
3. Buzzer overcurrent (needs transistor driver)
4. Buzzer is muted in settings

**Solutions:**

1. **Check wiring:**
   - Buzzer positive → D6 (GPIO12)
   - Buzzer negative (or ground) → GND
   - Verify connections are secure

2. **Verify power:**
   - Measure voltage at GPIO12 when buzzer should be active
   - Should show 3.3V HIGH when buzzer fires
   - Check multimeter reading with device powered

3. **Disable if unsafe:**
   - If buzzer draws too much current (> 12 mA) or becomes hot:
     - Disconnect it immediately
     - Add a NPN transistor driver (2N3904) or disable in config:
       ```cpp
       #define BUZZER_ENABLED false
       ```

4. **Check if muted:**
   - Dashboard "Device Settings" shows mute status
   - Click "Unmute" if muted
   - API endpoint: `POST /api/buzzer/mute` with `{"mute": false}`

5. **Test buzzer independently:**
   - Briefly connect buzzer positive to 3.3V from the ESP8266
   - If it beeps, the buzzer is working (wiring issue)
   - If no sound, the buzzer is dead

---

### LEDs Not Lighting Up

**Symptoms:**
- Red/Green/Blue/White LEDs don't turn on
- No indication of food expiry status or Wi-Fi connection
- LEDs might be dimly lit

**Causes:**
1. Wiring reversed (anode/cathode polarity)
2. 330Ω resistor missing or value wrong
3. GPIO not configured correctly
4. LED burned out

**Solutions:**

1. **Check LED polarity:**
   - LED anode (longer leg) → resistor → GPIO pin
   - LED cathode (shorter leg) → GND
   - If reversed, the LED won't light

2. **Verify resistor:**
   - Should be 330Ω (read the color bands: orange-orange-brown)
   - Use a multimeter to verify resistance
   - If open (∞ ohms) or very high (> 1kΩ), replace it

3. **Test with direct connection:**
   - Temporarily remove the resistor
   - Connect LED anode directly to 3.3V from ESP8266
   - LED cathode to GND
   - If it lights, the wiring is reversed or resistor is bad
   - If still dark, the LED may be burned out

4. **Check GPIO configuration:**
   - For Blue (GPIO2) and White (GPIO15), ensure they're enabled:
     ```cpp
     #define ENABLE_LED_BLUE 1
     #define ENABLE_LED_WHITE 1
     ```

5. **Replace LED if burned:**
   - If testing shows the LED is dead, replace it with a new one

---

### High Memory Usage ("Low Heap" Warnings)

**Symptoms:**
- Serial monitor shows "[WARN] Low heap! (nnnn bytes)"
- Dashboard occasionally unresponsive
- Device restarts unexpectedly

**Causes:**
1. Too many food items loaded
2. Memory leak in firmware
3. Excessive JSON allocations

**Solutions:**

1. **Reduce inventory size:**
   - Delete old or consumed items
   - Inventory limit is 50 items; stay well below that
   - API: `DELETE /api/foods/{id}`

2. **Monitor memory:**
   - Check device settings in dashboard
   - Should show 15+ KB free heap
   - If below 8 KB, restart the device

3. **Restart device periodically:**
   - `POST /api/restart` or power cycle
   - Clears temporary allocations

4. **Report memory leak:**
   - If problem persists after reducing inventory, may be a firmware bug
   - Check serial output for error messages
   - Open an issue on GitHub

---

### Wi-Fi Keeps Disconnecting

**Symptoms:**
- Device connects, then drops Wi-Fi after a few seconds
- Dashboard works briefly, then becomes unreachable
- OLED shows connection/disconnection cycles

**Causes:**
1. Weak Wi-Fi signal
2. SSID/password incorrect
3. Router power management or channel interference
4. ESP8266 antenna issue

**Solutions:**

1. **Check signal strength:**
   - Move the device closer to the router
   - Remove obstacles between device and router
   - Check dashboard: should show "Wi-Fi Signal: -40 to -50" (good) or similar

2. **Verify credentials:**
   - Confirm SSID and password are correct in `src/main.cpp`
   - Special characters or spaces? They must match exactly
   - Recompile and upload if changed

3. **Check 2.4 GHz band:**
   - ESP8266 only supports 2.4 GHz Wi-Fi
   - If router has separate 5 GHz, make sure device connects to 2.4 GHz

4. **Adjust router channel:**
   - Some channels (1, 6, 11 recommended in US/Europe)
   - Try a different channel in router settings
   - Avoid channels with strong interference nearby

5. **Restart router:**
   - Power cycle your Wi-Fi router
   - Wait 1 minute, then restart ESP8266

---

### Food Items Disappearing

**Symptoms:**
- Food items added, but gone after restart
- Inventory.json file is empty
- Dashboard shows "0 items" despite adding items

**Causes:**
1. File system corruption
2. Failed JSON write
3. Accidental deletion

**Solutions:**

1. **Check LittleFS:**
   - If filesystem corrupts, may lose data
   - Erase and reflash: `pio run --target erase`
   - Re-upload filesystem: `pio run --target uploadfs`

2. **Backup before restart:**
   - Export inventory regularly: `GET /api/export`
   - Save JSON file to your computer
   - If data is lost, can manually re-enter

3. **Report if persistent:**
   - If items consistently disappear, may be a write issue
   - Check serial output for errors
   - Open an issue with logs

---

### "Rate Limited" Error on API

**Symptoms:**
- API returns 429 error
- Dashboard shows toast: "Rate limited"
- Cannot add/edit items quickly

**Causes:**
- Sending more than 20 write requests per 10 seconds

**Solution:**
- Wait 10 seconds and retry
- Batch multiple operations into single requests if possible

---

### Serial Monitor Shows Garbage Text

**Symptoms:**
- Serial monitor displays corrupted/unreadable characters
- Looks like random symbols instead of English text

**Causes:**
- Baud rate mismatch

**Solution:**
- Ensure serial monitor baud rate is set to **115200**
- In Arduino IDE: Tools → Serial Monitor → Bottom right dropdown
- In PlatformIO: `pio device monitor -b 115200`

---

## Getting Help

If you encounter an issue not listed here:

1. **Check serial output:**
   ```bash
   pio device monitor -b 115200
   ```
   - Look for error messages or stack traces
   - Copy the entire output and include in issue report

2. **Provide information:**
   - Device type (NodeMCU ESP8266 CH340)
   - What you were doing when the issue occurred
   - Which OS you're using (Windows/Mac/Linux)
   - Any modifications you made to the code

3. **Open an issue:**
   - Go to the GitHub repository
   - Click "Issues" → "New Issue"
   - Describe the problem, attach serial logs

---

## Recovery Procedures

### Full Factory Reset

```bash
# Erase all flash (firmware, filesystem, settings)
pio run --target erase

# Wait 5 seconds

# Rebuild and upload firmware
pio run

# Wait for compilation

# Upload firmware
pio run --target upload

# Wait for upload

# Upload filesystem
pio run --target uploadfs

# Device will restart automatically
```

### Reload Default Settings

If `settings.json` is corrupted:

1. Connect to device AP mode ("FreshTrack")
2. Factory reset via API: `POST /api/restart` with erase flag (if implemented)
3. Or manually erase: `pio run --target erase`

### Restore from Backup

If you have a backup JSON from `GET /api/export`:

1. Create a new entry for each food item via the dashboard
2. Or parse the JSON and import via `POST /api/import` (if fully implemented)

---

## Performance Tuning

If the device feels slow:

1. **Reduce polling interval in dashboard:**
   - Edit `data/app.js`:
     ```javascript
     const POLL_INTERVAL = 15000; // Change to 30000 for less frequent updates
     ```

2. **Increase expiry check interval (less frequent alerts):**
   - Edit `include/config.h`:
     ```cpp
     #define INTERVAL_EXPIRY_CHECK_MS 120000UL  // Every 2 minutes instead of 60s
     ```

3. **Monitor Wi-Fi:**
   - If Wi-Fi is reconnecting frequently, it uses CPU time
   - Fix connection first (see Wi-Fi troubleshooting above)

---

**Still stuck?** Open an issue with detailed logs and hardware setup description.
