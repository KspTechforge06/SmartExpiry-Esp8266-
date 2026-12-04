/**
 * FreshTrack — ESP8266 Smart Food Expiry Reminder
 * Main firmware entry point, Wi-Fi + initialization
 */
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include "config.h"
#include "storage.h"
#include "settings.h"
#include "time_manager.h"
#include "sensors.h"
#include "inventory.h"
#include "expiry.h"
#include "alerts.h"
#include "display.h"
#include "web_server.h"

static const char* TAG = "MAIN";

// Wi-Fi state machine
enum WiFiStateEnum {
    WIFI_INIT,
    WIFI_CONNECTING,
    WIFI_STA_CONNECTED,
    WIFI_AP_MODE
};

WiFiStateEnum wifiState = WIFI_INIT;
uint32_t wifiAttemptTime = 0;

// Credentials (default)
String wifiSsid = "ksp";
String wifiPass = "psk662006";

void initWiFi();
void wifiLoop();
void printStats();
void _handleButtonSelection();

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println(F("\n\n====================================="));
    Serial.printf_P(PSTR("%s v%s — Smart Food Expiry Reminder\n"), FIRMWARE_NAME, FIRMWARE_VERSION);
    Serial.println(F("=====================================\n"));

    // ===== Initialize storage =====
    if (!storage.begin()) {
        Serial.println(F("FATAL: LittleFS failed. Halting."));
        while (1) delay(1000);
    }

    // ===== Load settings from JSON =====
    settings.wifiSsid[0] = '\0';
    settings.wifiPass[0] = '\0';

    // ===== Initialize all modules =====
    timeManager.begin();
    Serial.printf_P(PSTR("[SETUP] Time manager: %s\n"), timeManager.isValid() ? "valid" : "invalid");

    sensors.begin();
    inventory.begin();
    expiryEngine.begin();
    alerts.begin();
    bool displayOk = displayMgr.begin();
    Serial.printf_P(PSTR("[SETUP] OLED display: %s\n"), displayOk ? "OK" : "FAILED");

    // ===== Initialize Wi-Fi =====
    WiFi.mode(WIFI_STA);
    WiFi.setAutoConnect(true);
    WiFi.setAutoReconnect(true);
    initWiFi();
    wifiState = WIFI_CONNECTING;
    wifiAttemptTime = millis();

    // ===== Start web server =====
    webServerManager.begin();

    Serial.println(F("\n[SETUP] Initialization complete!\n"));
    delay(500);
}

void initWiFi() {
    // For testing: use hardcoded credentials
    WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
    Serial.printf_P(PSTR("[WIFI] Connecting to %s...\n"), wifiSsid.c_str());
}

void wifiLoop() {
    static uint32_t lastReconnect = 0;
    uint32_t now = millis();

    switch (wifiState) {
        case WIFI_CONNECTING: {
            if (WiFi.status() == WL_CONNECTED) {
                wifiState = WIFI_STA_CONNECTED;
                Serial.printf_P(PSTR("[WIFI] Connected! IP: %s\n"), WiFi.localIP().toString().c_str());
                timeManager.requestNtpSync();
                MDNS.begin(MDNS_HOSTNAME);
                MDNS.addService("http", "tcp", HTTP_PORT);
            } else if ((now - wifiAttemptTime) > WIFI_CONNECT_TIMEOUT_MS) {
                wifiState = WIFI_AP_MODE;
                WiFi.mode(WIFI_AP);
                WiFi.softAPConfig(AP_IP, AP_IP, IPAddress(255, 255, 255, 0));
                WiFi.softAP(AP_SSID_DEFAULT, AP_PASSWORD_DEFAULT);
                Serial.printf_P(PSTR("[WIFI] Starting AP: %s\n"), AP_SSID_DEFAULT);
            }
            break;
        }
        case WIFI_STA_CONNECTED: {
            if (WiFi.status() != WL_CONNECTED) {
                Serial.println(F("[WIFI] Disconnected, attempting reconnect"));
                wifiState = WIFI_CONNECTING;
                wifiAttemptTime = now;
                WiFi.reconnect();
            } else if ((now - lastReconnect) > WIFI_RECONNECT_INTERVAL) {
                // Periodic NTP resync
                timeManager.requestNtpSync();
                lastReconnect = now;
            }
            break;
        }
        case WIFI_AP_MODE: {
            // Stay in AP mode; user can change credentials via dashboard
            break;
        }
        default:
            break;
    }
}

void printStats() {
    static uint32_t lastPrint = 0;
    uint32_t now = millis();
    if ((now - lastPrint) < 60000) return;  // Every 60s
    lastPrint = now;

    uint32_t heapFree = ESP.getFreeHeap();
    Serial.printf_P(PSTR("[STATS] Heap free: %u bytes | Active items: %u | "),
                    heapFree, inventory.activeCount());
    Serial.printf_P(PSTR("Time: %s | OLED: %s\n"),
                    timeManager.isValid() ? "VALID" : "INVALID",
                    displayMgr.isPresent() ? "OK" : "FAIL");

    if (heapFree < HEAP_WARN_THRESHOLD) {
        Serial.printf_P(PSTR("[WARN] Low heap! (%u bytes)\n"), heapFree);
    }
}

void loop() {
    // ===== Non-blocking task scheduler =====
    timeManager.loop();
    wifiLoop();
    sensors.loop();
    expiryEngine.loop();
    alerts.loop();
    displayMgr.loop();
    webServerManager.loop();
    printStats();
    
    // ===== Button handling for item selection =====
    _handleButtonSelection();

    // Allow system to process Wi-Fi + interrupts
    yield();
}

void _handleButtonSelection() {
    static uint32_t lastButtonPress = 0;
    static int16_t currentItemIndex = 0;
    static bool inSelectionMode = false;
    
    uint32_t now = millis();
    bool btnPressed = sensors.isButtonPressed();
    
    // Debounce button press events (require 300ms gap between presses)
    if (btnPressed && (now - lastButtonPress) > 300) {
        lastButtonPress = now;
        
        // Enter/cycle selection mode
        if (!inSelectionMode) {
            inSelectionMode = true;
            currentItemIndex = 0;
        } else {
            currentItemIndex++;
        }
        
        // Get item at current index
        uint16_t itemCount = inventory.activeCount();
        if (itemCount == 0) {
            sensors.setSelectedItemId(nullptr);
            inSelectionMode = false;
            alerts.playPattern(1, true);  // Single long beep for "no items"
            return;
        }
        
        // Wrap around if past last item
        if (currentItemIndex >= itemCount) {
            currentItemIndex = 0;
        }
        
        // Find the Nth active item and select it
        const FoodItem* item = nullptr;
        uint16_t count = 0;
        uint16_t totalItems = inventory.totalCount();
        for (uint16_t i = 0; i < totalItems; i++) {
            const FoodItem* candidate = inventory.getItemAt(i);
            if (candidate && candidate->status == ITEM_ACTIVE) {
                if (count == currentItemIndex) {
                    item = candidate;
                    break;
                }
                count++;
            }
        }
        
        if (item) {
            sensors.setSelectedItemId(item->id);
            displayMgr.setScreen(OLED_SELECTION);
            
            // Play buzzer pattern: 1 short beep + 1 long beep for confirmation
            alerts.playPattern(1, false);  // Short beep
        }
    }
}
