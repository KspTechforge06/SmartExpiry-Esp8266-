/**
 * FreshTrack — OLED display (128x64 SSD1306, rotating screens)
 */
#include "display.h"
#include "inventory.h"
#include "expiry.h"
#include "sensors.h"
#include "time_manager.h"
#include "storage.h"

DisplayManager displayMgr;

static const char* TAG = "DISPLAY";

bool DisplayManager::begin() {
    if (!_oled.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDRESS)) {
        Serial.printf_P(PSTR("[DISPLAY] FAIL: Cannot initialize SSD1306 at 0x%02X\n"), OLED_I2C_ADDRESS);
        _present = false;
        return false;
    }

    _oled.clearDisplay();
    _oled.setTextSize(1);
    _oled.setTextColor(SSD1306_WHITE);
    _oled.setCursor(0, 0);
    _oled.println(F("FRESHTRACK"));
    _oled.println(F("Initializing..."));
    _oled.display();

    _present = true;
    _current = OLED_STARTUP;
    _lastSwitch = millis();

    Serial.println(F("[DISPLAY] OLED initialized OK"));
    return true;
}

void DisplayManager::loop() {
    if (!_present) return;

    uint32_t now = millis();

    // Check if forced screen is still active
    if (_force != OLED_STARTUP && (now - _forceUntil) >= 0) {
        _force = OLED_STARTUP;  // Reset to auto-rotate
    }

    // Determine which screen to show
    OledScreen target = _force;
    if (_force == OLED_STARTUP) {
        // Auto-rotate every INTERVAL_OLED_CYCLE_MS
        if ((now - _lastSwitch) >= INTERVAL_OLED_CYCLE_MS) {
            _current++;
            if (_current >= OLED_SCREEN_COUNT) _current = 0;
            _lastSwitch = now;
        }
        target = (OledScreen)_current;
    }

    _render();
}

void DisplayManager::_render() {
    if (!_present) return;

    _oled.clearDisplay();
    _oled.setTextSize(1);
    _oled.setTextColor(SSD1306_WHITE);
    _oled.setCursor(0, 0);

    switch (_current) {
        case OLED_STARTUP:
            _oled.println(F("    FRESHTRACK"));
            _oled.println(F(" Smart Food Monitor"));
            _oled.println(F(""));
            if (WiFi.status() == WL_CONNECTED) {
                _oled.println(F("    WiFi: OK"));
            } else if (WiFi.getMode() & WIFI_AP) {
                _oled.println(F("    AP Mode Active"));
            } else {
                _oled.println(F("   Connecting WiFi..."));
            }
            break;

        case OLED_NETWORK:
            _oled.println(F("FreshTrack.local"));
            _oled.println(F(""));
            _oled.println(F("IP Address:"));
            if (WiFi.status() == WL_CONNECTED) {
                _oled.println(WiFi.localIP().toString());
            } else if (WiFi.getMode() & WIFI_AP) {
                _oled.println(F("192.168.4.1"));
                _oled.println(F("(AP Mode)"));
            }
            break;

        case OLED_INVENTORY: {
            _oled.println(F("FOOD INVENTORY"));
            _oled.println(F(""));
            InventoryStats stats;
            inventory.computeStats(stats, timeManager.isValid());
            _oled.printf("Total:    %3u\n", stats.totalActive);
            _oled.printf("Expiring:  %2u\n", stats.expiringSoon + stats.urgent);
            _oled.printf("Expired:   %2u\n", stats.expired);
            break;
        }

        case OLED_ENVIRONMENT: {
            _oled.println(F("ENVIRONMENT"));
            _oled.println(F(""));
            const EnvReading& env = sensors.get();
            if (env.valid) {
                _oled.printf("Temp:  %.1f C\n", env.temperature);
                _oled.printf("Humidity: %.0f%%\n", env.humidity);
                _oled.println(F(""));
                _oled.println(F("Sensor: OK"));
            } else {
                _oled.println(F("Sensor: FAIL"));
            }
            break;
        }

        case OLED_ALERT: {
            _oled.println(F("  EXPIRY ALERT"));
            _oled.println(F(""));
            const FoodItem* urgent = expiryEngine.mostUrgentItem();
            if (urgent) {
                _oled.printf("%-16s\n", urgent->name);
                char expStr[11];
                timeManager.getLocalDate(expStr, sizeof(expStr));
                _oled.printf("Exp: %s\n", urgent->expiryDate);
                int16_t days = 0;
                timeManager.daysRemaining(urgent->expiryDate, days);
                _oled.printf("Days: %d\n", days);
            } else {
                _oled.println(F("No urgent items"));
            }
            break;
        }

        case OLED_TIME_SYNC:
            _oled.println(F(" TIME NOT SYNCED"));
            _oled.println(F(""));
            _oled.println(F("  Open Dashboard"));
            _oled.println(F("   To Sync Time"));
            break;

        case OLED_SELECTION: {
            _oled.println(F("SELECTED ITEM"));
            _oled.println(F(""));
            const char* selId = sensors.getSelectedItemId();
            if (selId && selId[0] != '\0') {
                const FoodItem* item = inventory.findItem(selId);
                if (item) {
                    _oled.printf("%-16s\n", item->name);
                    _oled.printf("Exp: %s\n", item->expiryDate);
                    int16_t days = 0;
                    timeManager.daysRemaining(item->expiryDate, days);
                    _oled.printf("Days: %d\n", days);
                    _oled.println(F(""));
                    _oled.println(F("[BTN to confirm]"));
                }
            } else {
                _oled.println(F("No selection"));
            }
            break;
        }

        default:
            _oled.println(F("Unknown screen"));
            break;
    }

    _oled.display();
}

void DisplayManager::showStartup(const char* wifiLine) {
    if (!_present) return;
    _current = OLED_STARTUP;
    _force = OLED_STARTUP;
    _forceUntil = millis() + 3000;
}

void DisplayManager::showNetwork(const char* ip) {
    if (!_present) return;
    _current = OLED_NETWORK;
}

void DisplayManager::showInventory(uint16_t total, uint16_t expiring, uint16_t expired) {
    if (!_present) return;
    _current = OLED_INVENTORY;
}

void DisplayManager::showEnvironment(float t, float h, bool ok) {
    if (!_present) return;
    _current = OLED_ENVIRONMENT;
}

void DisplayManager::showAlert(const char* name, const char* expiryStr, int16_t days) {
    if (!_present) return;
    _current = OLED_ALERT;
}

void DisplayManager::showTimeSync() {
    if (!_present) return;
    _current = OLED_TIME_SYNC;
    _force = OLED_TIME_SYNC;
    _forceUntil = millis() + 10000;
}

void DisplayManager::showStatusLine(const char* line) {
    if (!_present) return;
    // Could add footer support here
}

void DisplayManager::_wrapText(const char* text, int16_t x, int16_t y, uint8_t maxCharsPerLine) {
    // Utility for wrapping long text; not used in current screen set
    (void)text;
    (void)x;
    (void)y;
    (void)maxCharsPerLine;
}
