/**
 * FreshTrack — Persistent storage (LittleFS, atomic writes)
 */
#ifndef STORAGE_H
#define STORAGE_H

#include <ArduinoJson.h>
#include "config.h"

class Storage {
public:
    // Mount LittleFS. Never auto-formats. Returns false on failure.
    static bool begin();
    static bool isMounted() { return _mounted; }
    // Write JSON document atomically (write .tmp, rename over target).
    static bool writeJson(const char* path, JsonDocument& doc);
    // Read and parse a JSON file. Returns false if missing/corrupt.
    static bool readJson(const char* path, JsonDocument& doc);
    // Ensure default data files exist (only creates if missing)
    static void ensureDefaults();
    static bool fileExists(const char* path);
    static size_t fileRemaining(); // approx free LittleFS bytes
    static void getUsage(size_t& usedKb, size_t& totalKb);
    // History + notifications helpers (bounded collections)
    static bool appendHistory(const char* action, const char* id, const char* name);
    static bool appendNotification(const char* type, const char* title, const char* body,
                                   char* outId, size_t outIdLen);
    static bool markAllNotificationsRead();
    static bool clearNotifications();
    static bool markNotificationRead(const char* notifId);
    static uint16_t unreadNotificationCount();

private:
    static bool _mounted;
    static uint32_t _lastHistoryWrite;
    static uint32_t _lastNotifWrite;
};

extern Storage storage;

#endif // STORAGE_H