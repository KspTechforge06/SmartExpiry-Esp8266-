# 🔧 FreshTrack Wi-Fi Connectivity Fix

## Status: Device is WORKING but NOT on your Wi-Fi network

**Current Situation:**
- ✅ Firmware uploaded successfully
- ✅ Sensors working (DHT11: 27.9°C, 60% humidity)
- ✅ OLED display functioning
- ⚠️ Device in AP mode (couldn't connect to "ksp" Wi-Fi)

---

## QUICK FIX (2 minutes)

### **Option A: Use Device's Own Wi-Fi (Easiest)**

Your phone should **automatically see** a new Wi-Fi network called **"FreshTrack"**

**Steps:**
1. On phone → Settings → Wi-Fi
2. Find and tap **"FreshTrack"**
3. Enter password: **`freshtrack123`**
4. Open browser → Type: **`http://192.168.4.1`**
5. ✅ Dashboard loads!

**If you don't see "FreshTrack" SSID:**
→ See **Option B** below

---

### **Option B: Connect Device to Your Wi-Fi (Better)**

If you want device on your main Wi-Fi ("ksp"), fix the credentials:

**Step 1: Check Your Current Router Name**
1. On phone → Settings → Wi-Fi
2. What's the **SSID you normally connect to?**
3. Write it down exactly (case-sensitive!)

**Step 2: Edit Device Wi-Fi Settings**
```bash
cd /home/ksp/Documents/smartExpirySystem
nano src/main.cpp
```

**Step 3: Find and Edit Lines 31-32**

Currently shows:
```cpp
String wifiSsid = "ksp";
String wifiPass = "psk662006";
```

Change to your actual router:
```cpp
String wifiSsid = "YOUR_ROUTER_NAME";
String wifiPass = "YOUR_WIFI_PASSWORD";
```

**Example (if your router is "Jio_WiFi"):**
```cpp
String wifiSsid = "Jio_WiFi";
String wifiPass = "yourActualPassword";
```

**Step 4: Save**
- Press `Ctrl+X`
- Type `y` and press Enter

**Step 5: Recompile and Upload**
```bash
pio run
pio run --target upload
```

**Step 6: Wait 20 seconds**
Device will boot and attempt to connect to your router

**Step 7: Access Dashboard**
- If connected to your Wi-Fi: `http://freshtrack.local`
- Or find device IP from your router settings

---

## Troubleshooting

### "I see FreshTrack SSID but can't access 192.168.4.1"

**Try these in order:**
1. ✅ Are you **connected** to "FreshTrack" (check Wi-Fi icon)?
2. ✅ Restart phone's Wi-Fi (toggle off/on)
3. ✅ Restart device (unplug USB for 5 seconds, replug)
4. ✅ Try different browser
5. ✅ Clear browser cache: Settings → Apps → Browser → Storage → Clear Cache
6. ✅ Disable VPN on phone if active
7. ✅ Try `http://192.168.4.1:80` or `192.168.4.1:8080`

### "I don't see FreshTrack SSID on phone"

**Device is stuck connecting to "ksp" (your incorrect Wi-Fi)**

**Solutions:**
1. Check if router name "ksp" actually exists on your network
2. Verify password "psk662006" is correct (if device should use that Wi-Fi)
3. If router is different, use **Option B** above to change credentials
4. Check if router has 2.4GHz enabled (ESP8266 doesn't support 5GHz)

### "Device works but can't see it on main Wi-Fi network"

**This is normal!** ESP8266 is in AP mode (not connected to router)

**Solution:** Use **Option B** to give device the correct Wi-Fi credentials

---

## Verify Everything is Working

Once you can access the dashboard:

1. ✅ Dashboard loads at `192.168.4.1` or `freshtrack.local`
2. ✅ Check "Device" section shows:
   - Uptime: increasing
   - Heap Free: > 15 KB
   - Temperature/Humidity: showing current readings
3. ✅ Add a food item:
   - Click "Add Food"
   - Enter: Milk, Dairy, 1 L, expiry in 3 days
   - Save
4. ✅ Check OLED display (should show "FRESHTRACK" on first screen)
5. ✅ Listen for buzzer test (Device → "Test Buzzer")
6. ✅ Verify LEDs respond to inventory status

---

## Still Having Issues?

**Share with me:**
1. Screenshot of phone's Wi-Fi list (is "FreshTrack" visible? Y/N)
2. Your actual router name (SSID)
3. Can you connect to "FreshTrack"? (Y/N)
4. What error do you see at 192.168.4.1? (timeout, connection refused, blank page, etc.)

**Device IS working!** We just need to get it on your network or access via AP mode. 🚀

---

## Quick Reference

| Item | Current Value | Your Value |
|------|---|---|
| AP SSID | FreshTrack | - |
| AP Password | freshtrack123 | - |
| AP IP | 192.168.4.1 | - |
| Wi-Fi SSID (try to connect) | ksp | _____________ |
| Wi-Fi Password (try to connect) | psk662006 | _____________ |
| mDNS Hostname | freshtrack.local | - |

---

**Next Step:** Try accessing `http://192.168.4.1` from your phone while connected to "FreshTrack" Wi-Fi. Let me know what happens! ✅
