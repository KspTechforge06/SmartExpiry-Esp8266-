/**
 * FreshTrack — Central configuration
 * All pin assignments, thresholds, limits and tunable constants.
 * NOTE: Never hardcode Wi-Fi credentials here. They are stored in
 *       settings.json on LittleFS at runtime.
 */
#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ---------------------------------------------------------------- Version
#define FIRMWARE_NAME       "FreshTrack"
#define FIRMWARE_VERSION    "1.0.0"
#define HOSTNAME_DEFAULT    "freshtrack"

// ---------------------------------------------------------------- Pins (NodeMCU labels -> GPIO)
// OLED I2C
#define PIN_OLED_SDA        4       // D2
#define PIN_OLED_SCL        5       // D1
#define OLED_I2C_ADDRESS    0x3C    // Common; verify with I2C scanner if display stays blank
#define OLED_WIDTH          128
#define OLED_HEIGHT         64
#define OLED_RESET           -1      // Share reset with board

// DHT11
#define PIN_DHT             14      // D5
#define DHT_TYPE            DHT11

// Buzzer (active buzzer assumed; verify voltage/current before enabling)
#define PIN_BUZZER          12      // D6
#define BUZZER_ENABLED      true    // Set false if buzzer draw exceeds safe GPIO limits

// LEDs (boot-strapping pins D4/GPIO2 and D8/GPIO15 marked)
#define PIN_LED_RED         13      // D7  (safe)
#define PIN_LED_GREEN       16      // D0  (safe, no boot function, no PWM)
#define PIN_LED_BLUE        2       // D4  (BOOT-STRAPPING: keep as output, active HIGH is fine on NodeMCU built-in)
#define PIN_LED_WHITE       15      // D8  (BOOT-STRAPPING: must be LOW at boot; drive LOW init, blink via timer)
#define LED_ACTIVE_LOW      false   // Bare LEDs wired through resistor to GND -> active HIGH

// Optional LED disable flags if boot issues arise
#define ENABLE_LED_BLUE     true
#define ENABLE_LED_WHITE    true

// ---------------------------------------------------------------- Wi-Fi / network
#define WIFI_CONNECT_TIMEOUT_MS   20000UL
#define WIFI_RECONNECT_INTERVAL  30000UL  // Non-blocking retry every 30 s
#define AP_SSID_DEFAULT           "FreshTrack"
#define AP_PASSWORD_DEFAULT       "freshtrack123"  // >= 8 chars, user-changeable
#define AP_IP                     IPAddress(192, 168, 4, 1)
#define HTTP_PORT                 80
#define MDNS_HOSTNAME             "freshtrack"    // -> freshtrack.local

// ---------------------------------------------------------------- Time
#define NTP_SERVER_1       "pool.ntp.org"
#define NTP_SERVER_2       "time.google.com"
#define NTP_SERVER_3       "time.nist.gov"
#define TZ_OFFSET_SECONDS  (5 * 3600 + 30 * 60)   // IST, UTC+05:30
#define NTP_RESYNC_MS      (6UL * 3600UL * 1000UL) // Resync attempt every 6 hours
#define MILLIS_OVERFLOW_GUARD 0xA0000000UL         // Trigger re-sync well before rollover

// ---------------------------------------------------------------- Inventory limits
#define MAX_FOOD_ITEMS         50
#define MAX_NAME_LEN           64
#define MAX_NOTES_LEN          256
#define MAX_NOTIFICATIONS       100
#define MAX_HISTORY            200
#define MAX_ALERT_HISTORY_PER_ITEM 8

// ---------------------------------------------------------------- Storage
#define FS_INVENTORY_FILE   "/inventory.json"
#define FS_SETTINGS_FILE    "/settings.json"
#define FS_NOTIFICATIONS_FILE "/notifications.json"
#define FS_HISTORY_FILE     "/history.json"
#define FS_TMP_SUFFIX        ".tmp"
#define DEFAULT_JSON_SIZE   (JSON_OBJECT_SIZE(12) + 512)

// ---------------------------------------------------------------- Task intervals (all non-blocking)
#define INTERVAL_DHT_READ_MS      5000UL    // DHT11 ~5 s
#define INTERVAL_EXPIRY_CHECK_MS  60000UL   // 60 s
#define INTERVAL_OLED_CYCLE_MS    5000UL    // 5 s screen rotation
#define INTERVAL_ALERT_CHECK_MS   1000UL    // Buzzer pattern engine tick
#define INTERVAL_HEAP_CHECK_MS    60000UL   // Heap watchdog log
#define HEAP_WARN_THRESHOLD       8000      // bytes

// ---------------------------------------------------------------- Expiry classifications (days remaining)
#define EXPIRY_FRESH_DAYS      3   // >3 fresh, 2-3 expiring soon, 1 urgent, 0 today, <0 expired

// ---------------------------------------------------------------- Buzzer patterns (ms)
#define BEEP_SHORT_MS     120
#define BEEP_LONG_MS      400
#define BEEP_GAP_MS       180
#define PATTERN_SPACING_MS 3000UL   // Min spacing between repeated patterns

// ---------------------------------------------------------------- Environment thresholds (defaults; user-configurable)
#define TEMP_WARN_DEFAULT     30.0f   // °C
#define HUMIDITY_WARN_DEFAULT 75.0f   // %RH

// ---------------------------------------------------------------- Web server
#define MAX_BODY_INVENTORY    4096
#define MAX_BODY_SETTINGS     2048
#define MAX_BODY_TIME         256
#define RATE_LIMIT_WINDOW_MS  10000UL
#define RATE_LIMIT_MAX_WRITES 20      // Max write requests per window
#define API_KEY_HEADER        "X-FreshTrack-Key"   // Auth token for modification APIs

#endif // CONFIG_H
