/**
 * FreshTrack — Storage layer (LittleFS, atomic writes, bounded collections)
 */
#include "storage.h"
#include "time_manager.h"
#include <LittleFS.h>
#include <time.h>

Storage storage;
bool Storage::_mounted = false;
uint32_t Storage::_lastHistoryWrite = 0;
uint32_t Storage::_lastNotifWrite = 0;

static const char* TAG = "STORAGE";

bool Storage::begin() {
    if (!LittleFS.begin()) {
        Serial.println(F("[STORAGE] FAIL: LittleFS mount failed. Check filesystem or run recovery."));
        return false;
    }
    _mounted = true;
    Serial.println(F("[STORAGE] LittleFS mounted OK"));
    ensureDefaults();
    return true;
}

void Storage::ensureDefaults() {
    if (!fileExists(FS_INVENTORY_FILE)) {
        JsonDocument doc;
        doc["items"] = JsonArray();
        writeJson(FS_INVENTORY_FILE, doc);
    }
    if (!fileExists(FS_SETTINGS_FILE)) {
        JsonDocument doc;
        doc["wifiSsid"] = "";
        doc["wifiPass"] = "";
        doc["apPassword"] = AP_PASSWORD_DEFAULT;
        doc["buzzerEnabled"] = BUZZER_ENABLED;
        doc["buzzerMuted"] = false;
        doc["quietFrom"] = 23;
        doc["quietTo"] = 7;
        doc["tempWarn"] = TEMP_WARN_DEFAULT;
        doc["humWarn"] = HUMIDITY_WARN_DEFAULT;
        doc["remind3"] = 3;
        doc["remind1"] = 1;
        doc["apiKey"] = "";  // Generated at startup
        writeJson(FS_SETTINGS_FILE, doc);
    }
    if (!fileExists(FS_NOTIFICATIONS_FILE)) {
        JsonDocument doc;
        doc["notifications"] = JsonArray();
        writeJson(FS_NOTIFICATIONS_FILE, doc);
    }
    if (!fileExists(FS_HISTORY_FILE)) {
        JsonDocument doc;
        doc["history"] = JsonArray();
        writeJson(FS_HISTORY_FILE, doc);
    }
}

bool Storage::writeJson(const char* path, JsonDocument& doc) {
    if (!_mounted) return false;

    // Write to .tmp first
    String tmpPath = String(path) + FS_TMP_SUFFIX;
    File tmpFile = LittleFS.open(tmpPath, "w");
    if (!tmpFile) {
        Serial.printf_P(PSTR("[STORAGE] FAIL: Cannot open %s\n"), tmpPath.c_str());
        return false;
    }
    serializeJson(doc, tmpFile);
    tmpFile.close();

    // Rename over target (atomic on SPIFFS/LittleFS)
    if (fileExists(path)) {
        LittleFS.remove(path);
    }
    if (LittleFS.rename(tmpPath, path)) {
        Serial.printf_P(PSTR("[STORAGE] Wrote %s\n"), path);
        return true;
    } else {
        Serial.printf_P(PSTR("[STORAGE] FAIL: Rename %s failed\n"), tmpPath.c_str());
        return false;
    }
}

bool Storage::readJson(const char* path, JsonDocument& doc) {
    if (!_mounted || !fileExists(path)) {
        Serial.printf_P(PSTR("[STORAGE] File not found: %s\n"), path);
        return false;
    }
    File f = LittleFS.open(path, "r");
    if (!f) {
        Serial.printf_P(PSTR("[STORAGE] FAIL: Cannot open %s\n"), path);
        return false;
    }
    DeserializationError err = deserializeJson(doc, f);
    f.close();
    if (err) {
        Serial.printf_P(PSTR("[STORAGE] JSON parse error: %s\n"), err.c_str());
        return false;
    }
    return true;
}

bool Storage::fileExists(const char* path) {
    if (!_mounted) return false;
    return LittleFS.exists(path);
}

size_t Storage::fileRemaining() {
    if (!_mounted) return 0;
    FSInfo info;
    LittleFS.info(info);
    return (size_t)(info.totalBytes - info.usedBytes);
}

void Storage::getUsage(size_t& usedKb, size_t& totalKb) {
    usedKb = 0;
    totalKb = 0;
    if (!_mounted) return;
    FSInfo info;
    LittleFS.info(info);
    usedKb = info.usedBytes / 1024;
    totalKb = info.totalBytes / 1024;
}

bool Storage::appendHistory(const char* action, const char* id, const char* name) {
    uint32_t now = millis();
    if ((now - _lastHistoryWrite) < 1000) return true;  // throttle writes

    JsonDocument doc;
    if (!readJson(FS_HISTORY_FILE, doc)) return false;

    JsonArray hist = doc["history"];
    if (hist.size() >= MAX_HISTORY) {
        // Remove oldest
        hist.remove(0);
    }

    JsonObject entry = hist.add<JsonObject>();
    entry["timestamp"] = timeManager.nowUnix();
    entry["action"] = action;
    entry["id"] = id;
    entry["name"] = name;

    _lastHistoryWrite = now;
    return writeJson(FS_HISTORY_FILE, doc);
}

bool Storage::appendNotification(const char* type, const char* title, const char* body,
                                 char* outId, size_t outIdLen) {
    uint32_t now = millis();
    if ((now - _lastNotifWrite) < 500) return true;

    JsonDocument doc;
    if (!readJson(FS_NOTIFICATIONS_FILE, doc)) return false;

    JsonArray notifs = doc["notifications"];
    if (notifs.size() >= MAX_NOTIFICATIONS) {
        notifs.remove(0);
    }

    JsonObject notif = notifs.add<JsonObject>();
    snprintf(outId, outIdLen, "n%lu", (unsigned long)millis());
    notif["id"] = outId;
    notif["type"] = type;
    notif["title"] = title;
    notif["body"] = body;
    notif["timestamp"] = timeManager.nowUnix();
    notif["read"] = false;

    _lastNotifWrite = now;
    return writeJson(FS_NOTIFICATIONS_FILE, doc);
}

bool Storage::markAllNotificationsRead() {
    JsonDocument doc;
    if (!readJson(FS_NOTIFICATIONS_FILE, doc)) return false;
    JsonArray notifs = doc["notifications"];
    for (JsonObject n : notifs) {
        n["read"] = true;
    }
    return writeJson(FS_NOTIFICATIONS_FILE, doc);
}

bool Storage::clearNotifications() {
    JsonDocument doc;
    doc["notifications"] = JsonArray();
    return writeJson(FS_NOTIFICATIONS_FILE, doc);
}

bool Storage::markNotificationRead(const char* notifId) {
    JsonDocument doc;
    if (!readJson(FS_NOTIFICATIONS_FILE, doc)) return false;
    JsonArray notifs = doc["notifications"];
    for (JsonObject n : notifs) {
        if (strcmp(n["id"].as<const char*>(), notifId) == 0) {
            n["read"] = true;
            return writeJson(FS_NOTIFICATIONS_FILE, doc);
        }
    }
    return false;
}

uint16_t Storage::unreadNotificationCount() {
    JsonDocument doc;
    if (!readJson(FS_NOTIFICATIONS_FILE, doc)) return 0;
    JsonArray notifs = doc["notifications"];
    uint16_t count = 0;
    for (JsonObject n : notifs) {
        if (!n["read"]) count++;
    }
    return count;
}
