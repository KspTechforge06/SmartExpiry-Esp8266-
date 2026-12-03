/**
 * FreshTrack — Settings model (stored in settings.json)
 * Declared here so all modules can access one global instance.
 */
#ifndef SETTINGS_H
#define SETTINGS_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include "config.h"

struct Settings {
    // Wi-Fi
    char wifiSsid[33] = "";
    char wifiPass[65] = "";
    char apPassword[33] = "";  // Set later from config

    // Alerts
    bool    buzzerEnabled = true;
    bool    buzzerMuted = false;
    uint8_t quietFrom = 23;   // hour
    uint8_t quietTo = 7;      // hour

    // Environment thresholds
    float tempWarn = 30.0f;
    float humWarn = 75.0f;

    // Reminder thresholds (days before expiry to alert)
    uint8_t remind3 = 3;
    uint8_t remind1 = 1;

    // Auth key for modification APIs (random on first boot)
    char apiKey[33] = "";

    // Load/save
    void load(JsonObject& o);
    void save();
    void loadFromFs();
};

extern Settings settings;

#endif // SETTINGS_H
