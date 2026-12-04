/**
 * FreshTrack — OLED display (SSD1306 128x64, rotating screens)
 */
#ifndef DISPLAY_H
#define DISPLAY_H

#include <Adafruit_SSD1306.h>
#include <ESP8266WiFi.h>
#include "config.h"
#include "inventory.h"
#include "expiry.h"
#include "sensors.h"
#include "time_manager.h"

enum OledScreen : uint8_t {
    OLED_STARTUP = 0,
    OLED_NETWORK,
    OLED_INVENTORY,
    OLED_ENVIRONMENT,
    OLED_ALERT,
    OLED_TIME_SYNC,
    OLED_SELECTION,       // Button-selected item
    OLED_SCREEN_COUNT
};

class DisplayManager {
public:
    bool begin();
    void loop();               // rotates screens every INTERVAL_OLED_CYCLE_MS
    void setScreen(OledScreen s) { _force = s; _forceUntil = millis() + 10000UL; }
    void showStartup(const char* wifiLine);
    void showNetwork(const char* ip);
    void showInventory(uint16_t total, uint16_t expiring, uint16_t expired);
    void showEnvironment(float t, float h, bool ok);
    void showAlert(const char* name, const char* expiryStr, int16_t days);
    void showTimeSync();
    void showStatusLine(const char* line);   // small footer
    bool isPresent() const { return _present; }

private:
    Adafruit_SSD1306 _oled{OLED_WIDTH, OLED_HEIGHT, &Wire, OLED_RESET};
    bool _present = false;
    uint8_t _current = OLED_STARTUP;
    uint32_t _lastSwitch = 0;
    OledScreen _force = OLED_STARTUP;
    uint32_t _forceUntil = 0;
    void _render();
    void _wrapText(const char* text, int16_t x, int16_t y, uint8_t maxCharsPerLine);
};

extern DisplayManager displayMgr;
extern class Inventory inventory;
extern class TimeManager timeManager;
extern class ExpiryEngine expiryEngine;
extern class Sensors sensors;

#endif // DISPLAY_H
