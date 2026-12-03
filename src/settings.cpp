/**
 * FreshTrack — Settings management
 */
#include "settings.h"
#include "storage.h"

Settings settings;

void Settings::load(JsonObject& o) {
    strlcpy(wifiSsid, o["wifiSsid"].as<const char*>(), sizeof(wifiSsid));
    strlcpy(wifiPass, o["wifiPass"].as<const char*>(), sizeof(wifiPass));
    strlcpy(apPassword, o["apPassword"] | AP_PASSWORD_DEFAULT, sizeof(apPassword));
    buzzerEnabled = o["buzzerEnabled"] | BUZZER_ENABLED;
    buzzerMuted = o["buzzerMuted"] | false;
    quietFrom = o["quietFrom"] | 23;
    quietTo = o["quietTo"] | 7;
    tempWarn = o["tempWarn"] | TEMP_WARN_DEFAULT;
    humWarn = o["humWarn"] | HUMIDITY_WARN_DEFAULT;
    remind3 = o["remind3"] | 3;
    remind1 = o["remind1"] | 1;
    strlcpy(apiKey, o["apiKey"].as<const char*>(), sizeof(apiKey));
}

void Settings::loadFromFs() {
    JsonDocument doc;
    if (storage.readJson(FS_SETTINGS_FILE, doc)) {
        JsonObject obj = doc.as<JsonObject>();
        load(obj);
    }
}

void Settings::save() {
    JsonDocument doc;
    doc["wifiSsid"] = wifiSsid;
    doc["wifiPass"] = wifiPass;
    doc["apPassword"] = apPassword;
    doc["buzzerEnabled"] = buzzerEnabled;
    doc["buzzerMuted"] = buzzerMuted;
    doc["quietFrom"] = quietFrom;
    doc["quietTo"] = quietTo;
    doc["tempWarn"] = tempWarn;
    doc["humWarn"] = humWarn;
    doc["remind3"] = remind3;
    doc["remind1"] = remind1;
    doc["apiKey"] = apiKey;
    storage.writeJson(FS_SETTINGS_FILE, doc);
}
