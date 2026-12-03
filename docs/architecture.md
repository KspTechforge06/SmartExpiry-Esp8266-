# FreshTrack — System Architecture

## Overview

FreshTrack is a fully self-contained IoT system running on a single ESP8266 NodeMCU board. All business logic, storage, and web serving occur on the device itself. No cloud, external database, or additional compute is required.

## System Architecture Diagram

```
┌─────────────────────────────────────────────────────────────┐
│                    User's Local Network                       │
├─────────────────────────────────────────────────────────────┤
│                                                               │
│    Phone / Laptop                                            │
│    (Browser: Chrome, Safari, Firefox)                        │
│           │                                                  │
│           │ HTTP requests (port 80)                          │
│           │ WebSocket polling (Fetch API)                    │
│           │                                                  │
│           ↓                                                  │
│  ┌────────────────────────────────────────────────────┐     │
│  │      ESP8266 NodeMCU CH340                         │     │
│  ├────────────────────────────────────────────────────┤     │
│  │                                                    │     │
│  │  ┌─ HTTP Server (port 80) ─────────────────────┐  │     │
│  │  │  - Serves index.html, style.css, app.js    │  │     │
│  │  │  - REST API endpoints (/api/*)             │  │     │
│  │  │  - CORS headers                             │  │     │
│  │  │  - Basic auth (X-FreshTrack-Key header)    │  │     │
│  │  └────────────────────────────────────────────┘  │     │
│  │                      ↑                            │     │
│  │                      │                            │     │
│  │  ┌─ Firmware Core ───────────────────────────┐   │     │
│  │  │                                            │   │     │
│  │  │  - Main Loop (non-blocking task scheduler)│   │     │
│  │  │  - Wi-Fi Manager (STA + AP fallback)      │   │     │
│  │  │  - mDNS (freshtrack.local)                │   │     │
│  │  │                                            │   │     │
│  │  ├─ Time Manager ──────────────────────────┐ │   │     │
│  │  │  - NTP sync (pool.ntp.org)               │ │   │     │
│  │  │  - Browser time sync (/api/time/sync)    │ │   │     │
│  │  │  - IST (UTC+5:30) timezone               │ │   │     │
│  │  │  - Civil date calculations               │ │   │     │
│  │  └────────────────────────────────────────┘ │   │     │
│  │                                            │   │     │
│  │  ├─ Storage Manager (LittleFS) ──────────┐ │   │     │
│  │  │  - inventory.json (food items)        │ │   │     │
│  │  │  - settings.json (config)              │ │   │     │
│  │  │  - notifications.json (alerts)         │ │   │     │
│  │  │  - history.json (activity log)         │ │   │     │
│  │  │  - Atomic .tmp writes                  │ │   │     │
│  │  └────────────────────────────────────────┘ │   │     │
│  │                                            │   │     │
│  │  ├─ Inventory Manager ────────────────────┐ │   │     │
│  │  │  - CRUD operations (add, edit, delete) │ │   │     │
│  │  │  - Item status (active, consumed, etc.)│ │   │     │
│  │  │  - Validation & persistence            │ │   │     │
│  │  └────────────────────────────────────────┘ │   │     │
│  │                                            │   │     │
│  │  ├─ Expiry Engine ─────────────────────┐  │   │     │
│  │  │  - 60-second check cycle             │  │   │     │
│  │  │  - Daysremaining calculation         │  │   │     │
│  │  │  - Alert generation (3d, 1d, 0d, ex)│  │   │     │
│  │  │  - Duplicate prevention              │  │   │     │
│  │  └────────────────────────────────────┘  │   │     │
│  │                                            │   │     │
│  │  ├─ Sensor Manager ───────────────────────┐ │   │     │
│  │  │  - DHT11 reads (5-second interval)     │ │   │     │
│  │  │  - Temperature & humidity              │ │   │     │
│  │  │  - Threshold warnings                  │ │   │     │
│  │  │  - Connection health checks            │ │   │     │
│  │  └────────────────────────────────────────┘ │   │     │
│  │                                            │   │     │
│  │  ├─ Alert Manager ────────────────────────┐ │   │     │
│  │  │  - Buzzer patterns (1, 2, 3 beeps)    │ │   │     │
│  │  │  - LED indicators (Red/Green/Blue)     │ │   │     │
│  │  │  - Quiet hours support                 │ │   │     │
│  │  │  - Mute controls                       │ │   │     │
│  │  └────────────────────────────────────────┘ │   │     │
│  │                                            │   │     │
│  │  ├─ Display Manager ──────────────────────┐ │   │     │
│  │  │  - OLED 128x64 rotation (5-sec cycle) │ │   │     │
│  │  │  - Startup/Network/Inventory screens  │ │   │     │
│  │  │  - Environment readings                │ │   │     │
│  │  │  - Alert prioritization                │ │   │     │
│  │  └────────────────────────────────────────┘ │   │     │
│  │                                            │   │     │
│  │  └────────────────────────────────────────┘   │     │
│  │                                               │     │
│  ├─ Hardware I/O Drivers ──────────────────────┤     │
│  │ - I2C (SDA/SCL) → OLED + DHT11              │     │
│  │ - GPIO digital → Red/Green/Blue/White LEDs  │     │
│  │ - GPIO PWM → Buzzer                         │     │
│  │ - Wi-Fi (via ESP8266 SDK)                   │     │
│  └────────────────────────────────────────────┘     │
│                                                       │
│  ┌─────────────────────────────────────────────────┐ │
│  │          Physical Hardware Components           │ │
│  │  ┌─────────┬────────┬─────────┬──────┐          │ │
│  │  │ OLED    │  DHT11 │   LEDs  │Buzzer│          │ │
│  │  │ SSD1306 │        │   (4)   │      │          │ │
│  │  └─────────┴────────┴─────────┴──────┘          │ │
│  └─────────────────────────────────────────────────┘ │
│                                                       │
└─────────────────────────────────────────────────────┘
```

## Module Interactions

### Startup Sequence

1. **Firmware Boot** (`main.cpp::setup()`)
   - Initialize Serial (115200 baud)
   - Mount LittleFS filesystem
   - Initialize TimeManager (time marked invalid)
   - Initialize Sensors (DHT11)
   - Load Inventory from JSON
   - Initialize ExpiryEngine
   - Initialize AlertManager
   - Initialize DisplayManager (OLED)
   - Connect to Wi-Fi (STA mode with AP fallback)
   - Start HTTP web server + mDNS
   - Begin task scheduler

2. **Wi-Fi Connection**
   - Attempt to connect to configured SSID/password
   - If timeout (20s), start AP mode with password "freshtrack123"
   - On success, request NTP sync and announce mDNS service

3. **Time Synchronization**
   - If NTP succeeds, TimeManager is marked valid
   - If user visits dashboard and time is invalid, offer browser time sync
   - Browser sends Unix timestamp via POST /api/time/sync
   - TimeManager syncs and triggers immediate expiry check

4. **Main Loop** (`main.cpp::loop()`)
   - Continuously calls non-blocking managers:
     - `timeManager.loop()` — NTP re-attempts
     - `wifiLoop()` — Reconnection logic
     - `sensors.loop()` — DHT11 read tick
     - `expiryEngine.loop()` — 60s expiry check
     - `alerts.loop()` — Buzzer patterns + LED updates
     - `displayMgr.loop()` — OLED screen rotation
     - `webServerManager.loop()` — HTTP client handling
   - All tasks use `millis()`-based timing; no `delay()` calls

### Data Flow: Food Item to Expiry Alert

1. **User Adds Food** (UI → REST API)
   - Form submitted with name, category, expiry date
   - API validates via `inventory.h::validateItem()`
   - `Inventory::addItem()` creates new FoodItem, assigns ID
   - Item written to `inventory.json` via atomic LittleFS write

2. **Expiry Engine Checks** (60s cycle)
   - `ExpiryEngine::forceCheck()` iterates active items
   - For each item: `TimeManager::daysRemaining()` calculates civil days
   - `ExpiryEngine::classify()` returns status (FRESH, EXPIRING_SOON, etc.)
   - If status triggers alert (3d, 1d, 0d, expired):
     - `Inventory::markAlertSent()` records alert key to prevent duplication
     - `Storage::appendNotification()` creates notification
     - `AlertManager::playPattern()` queues buzzer beeps
     - Notification JSON updated

3. **Dashboard Receives Alert** (Polling)
   - Browser polls `/api/notifications` every 15s
   - Toast notification shown in browser
   - User can dismiss or export history

### Data Flow: Time Sync (No RTC)

**Scenario:** Device powered off, Wi-Fi unavailable on boot.

1. User opens dashboard in browser (connects via phone hotspot or portable Wi-Fi)
2. Dashboard detects `time invalid` via `/api/time` → `{"valid": false}`
3. Dashboard shows warning and displays "Sync Time" button
4. User clicks "Sync Time"
5. Browser sends `POST /api/time/sync` with:
   ```json
   {
     "timestamp": 1796284800,
     "timezoneOffsetMinutes": 330
   }
   ```
6. ESP8266 receives, calls `TimeManager::syncFromBrowser()`:
   - Sets system time via `settimeofday()`
   - Marks time as valid
   - Triggers `ExpiryEngine::forceCheck()` immediately
7. Next expiry check uses valid local date for calculations

### Data Persistence & Atomicity

**All JSON writes use atomic .tmp strategy:**

1. Write new data to `/path/file.json.tmp`
2. Flush and close file
3. Delete old `/path/file.json`
4. Rename `.tmp` → `.json`
5. Result: Either old or new data, never partial/corrupt

**Bounded Collections:**
- Notifications: max 100 records
- History: max 200 records
- Alert history per item: max 8 records
- When limit reached, oldest entries removed

## Module Responsibilities

| Module | Responsibility |
|--------|-----------------|
| **config.h** | Pin assignments, thresholds, limits, constants |
| **main.cpp** | Initialization, main loop, Wi-Fi state machine |
| **time_manager.cpp** | NTP sync, browser sync, civil date calculations |
| **storage.cpp** | LittleFS mount, JSON read/write, atomic writes, history/notif append |
| **sensors.cpp** | DHT11 reads, threshold checks, error handling |
| **inventory.cpp** | CRUD, validation, item storage, alert history |
| **expiry.cpp** | 60s check cycle, daysremaining calc, alert generation, status classification |
| **alerts.cpp** | Buzzer patterns, LED control, quiet hours |
| **display.cpp** | OLED screen rotation, 5-screen carousel |
| **web_server.cpp** | HTTP server, REST endpoints, JSON responses, auth/rate limiting |

## Memory & Performance Characteristics

- **Heap:** ESP8266 has ~40 KB available. FreshTrack targets < 20 KB at runtime.
- **Flash:** ~200 KB for firmware binary, ~200 KB for LittleFS data partition.
- **Blocking:** No `delay()` in production. All tasks use non-blocking `millis()` timing.
- **Inventory Capacity:** 50 items tested and stable. Exceeding this requires heap testing.
- **Task Intervals:**
  - DHT11 reads: 5 seconds
  - Expiry checks: 60 seconds
  - OLED rotation: 5 seconds
  - LED updates: polled in alerts.loop()
  - Buzzer patterns: tick-based, non-blocking

## Security Model

- **Local Network Only:** No public internet exposure. Run only on trusted networks.
- **API Authentication:** `X-FreshTrack-Key` header for write endpoints (GET is public).
- **Wi-Fi Storage:** Credentials stored in `settings.json`, never hardcoded in source.
- **Input Validation:** All JSON validated server-side. Field lengths, date formats, ranges checked.
- **XSS Prevention:** User input escaped before HTML rendering in frontend.
- **CORS:** Permissive for local access. Set in HTTP responses.
- **Rate Limiting:** Basic throttling on write endpoints (20 requests per 10s).

## Failure Modes & Recovery

| Failure | Recovery |
|---------|----------|
| LittleFS mount fails | Halt with error message on serial. Manual factory reset needed. |
| OLED init fails | Log error. Continue operation; dashboard still functional. |
| DHT11 disconnected | Sensor marked as failed; readings stop. Warnings displayed. |
| Wi-Fi unavailable | Fall back to AP mode. User can browse dashboard via AP IP. |
| NTP timeout | Continue with last known time. Browser sync offers a workaround. |
| Heap critically low | Log warning. Existing functionality preserved. |
| JSON parse error | Log and use default values. File not updated. |
| Expiry check cycles | Automatic recovery on next 60s check. |

## Extensibility

To add new endpoints, sensors, or functionality:

1. Add definitions to relevant header files (`include/`)
2. Implement logic in corresponding `src/` files
3. Register new HTTP routes in `WebServerManager::begin()`
4. Update frontend UI (`data/app.js`) to consume new endpoints
5. Test compile: `pio run`
6. Update documentation

## Deployment Checklist

- [ ] Configure Wi-Fi SSID and password in `src/main.cpp` (or add settings API)
- [ ] Update IST timezone if running in a different region
- [ ] Test all hardware: OLED, DHT11, LEDs, buzzer
- [ ] Compile firmware: `pio run`
- [ ] Upload firmware: `pio run --target upload`
- [ ] Upload filesystem: `pio run --target uploadfs`
- [ ] Monitor serial: `pio device monitor -b 115200`
- [ ] Connect to Wi-Fi network
- [ ] Access dashboard at `http://freshtrack.local` or `http://<IP>`
- [ ] Add food items and verify expiry alerts
- [ ] Test time sync (browser → NTP)
