/**
 * FreshTrack — Expiry monitoring engine (60s check cycle)
 */
#include "expiry.h"
#include "storage.h"
#include "alerts.h"
#include <cstring>

ExpiryEngine expiryEngine;

static const char* TAG = "EXPIRY";

void ExpiryEngine::begin() {
    _lastCheck = 0;
    _worst = STATUS_FRESH;
}

void ExpiryEngine::loop() {
    uint32_t now = millis();
    if ((now - _lastCheck) >= INTERVAL_EXPIRY_CHECK_MS) {
        forceCheck();
    }
}

void ExpiryEngine::forceCheck() {
    if (!timeManager.isValid()) {
        _worst = STATUS_UNKNOWN_TIME;
        return;
    }

    _lastCheck = millis();
    _worst = STATUS_FRESH;

    for (uint16_t i = 0; i < inventory.totalCount(); i++) {
        FoodItem* item = inventory.getItemAt(i);
        if (!item || item->status != ITEM_ACTIVE) continue;

        int16_t daysRemaining = 0;
        if (!timeManager.daysRemaining(item->expiryDate, daysRemaining)) {
            continue;
        }

        _processItem(*item, daysRemaining);
    }

    // Persist inventory to LittleFS after expiry check
    JsonDocument doc;
    inventory.toJson(doc);
    storage.writeJson(FS_INVENTORY_FILE, doc);

    Serial.printf_P(PSTR("[EXPIRY] Check complete. Worst status: %u\n"), _worst);
}

ExpiryStatus ExpiryEngine::classify(int16_t daysRemaining) {
    if (daysRemaining > 3) return STATUS_FRESH;
    if (daysRemaining >= 2 && daysRemaining <= 3) return STATUS_EXPIRING_SOON;
    if (daysRemaining == 1) return STATUS_URGENT;
    if (daysRemaining == 0) return STATUS_EXPIRES_TODAY;
    return STATUS_EXPIRED;
}

const char* ExpiryEngine::statusLabel(ExpiryStatus s) {
    switch (s) {
        case STATUS_FRESH: return "Fresh";
        case STATUS_EXPIRING_SOON: return "Expiring soon";
        case STATUS_URGENT: return "Urgent";
        case STATUS_EXPIRES_TODAY: return "Expires today";
        case STATUS_EXPIRED: return "Expired";
        case STATUS_CONSUMED: return "Consumed";
        case STATUS_DISCARDED: return "Discarded";
        case STATUS_UNKNOWN_TIME: return "Time invalid";
        default: return "?";
    }
}

uint32_t ExpiryEngine::statusColor(ExpiryStatus s) {
    switch (s) {
        case STATUS_FRESH: return 0x00FF00;      // Green
        case STATUS_EXPIRING_SOON: return 0xFFFF00;  // Yellow
        case STATUS_URGENT: return 0xFF8800;     // Orange
        case STATUS_EXPIRES_TODAY: return 0xFF0000;  // Red
        case STATUS_EXPIRED: return 0x880000;    // Dark red
        default: return 0x808080;                // Gray
    }
}

const FoodItem* ExpiryEngine::mostUrgentItem() const {
    const FoodItem* worst = nullptr;
    int16_t worstDays = 999;

    for (uint16_t i = 0; i < inventory.totalCount(); i++) {
        FoodItem* item = inventory.getItemAt(i);
        if (!item || item->status != ITEM_ACTIVE) continue;

        int16_t days = 0;
        if (!timeManager.daysRemaining(item->expiryDate, days)) continue;

        if (days < worstDays) {
            worstDays = days;
            worst = item;
        }
    }
    return worst;
}

uint8_t ExpiryEngine::systemSeverity() const {
    if (!timeManager.isValid()) return 4;  // Invalid time is most severe

    uint8_t maxSev = 0;
    for (uint16_t i = 0; i < inventory.totalCount(); i++) {
        FoodItem* item = inventory.getItemAt(i);
        if (!item || item->status != ITEM_ACTIVE) continue;

        int16_t days = 0;
        if (!timeManager.daysRemaining(item->expiryDate, days)) continue;

        ExpiryStatus st = classify(days);
        uint8_t sev = 0;
        if (st == STATUS_FRESH) sev = 0;
        else if (st == STATUS_EXPIRING_SOON) sev = 1;
        else if (st == STATUS_URGENT) sev = 2;
        else if (st == STATUS_EXPIRES_TODAY || st == STATUS_EXPIRED) sev = 3;

        if (sev > maxSev) maxSev = sev;
    }
    return maxSev;
}

void ExpiryEngine::_processItem(FoodItem& item, int16_t days) {
    ExpiryStatus st = classify(days);

    // Update worst
    if (st > _worst) _worst = st;

    // Raise alerts if new
    if (days == 3) {
        if (_raiseAlertIfNew(item, "d3", days)) {
            char msg[80];
            snprintf(msg, sizeof(msg), "%s expires in 3 days", item.name);
            storage.appendNotification("expiry", "3 Days", msg, nullptr, 0);
            alerts.playPattern(1, false);
        }
    } else if (days == 1) {
        if (_raiseAlertIfNew(item, "d1", days)) {
            char msg[80];
            snprintf(msg, sizeof(msg), "%s expires in 1 day", item.name);
            storage.appendNotification("expiry", "1 Day", msg, nullptr, 0);
            alerts.playPattern(2, false);
        }
    } else if (days == 0) {
        if (_raiseAlertIfNew(item, "d0", days)) {
            char msg[80];
            snprintf(msg, sizeof(msg), "%s expires today", item.name);
            storage.appendNotification("expiry", "Today", msg, nullptr, 0);
            alerts.playPattern(3, false);
        }
    } else if (days < 0 && days >= -1) {  // Just expired
        if (_raiseAlertIfNew(item, "ex", days)) {
            char msg[80];
            snprintf(msg, sizeof(msg), "%s has expired", item.name);
            storage.appendNotification("expiry", "Expired", msg, nullptr, 0);
            alerts.playPattern(3, true);
        }
    }
}

bool ExpiryEngine::_raiseAlertIfNew(FoodItem& item, const char* key, int16_t days) {
    if (inventory.hasAlertBeenSent(item, key)) {
        return false;
    }
    inventory.markAlertSent(item, key);
    Serial.printf_P(PSTR("[EXPIRY] Alert: %s (%s, %d days)\n"), item.name, key, days);
    return true;
}

void ExpiryEngine::_updateWorst() {
    _worst = STATUS_FRESH;
    // Computed during forceCheck()
}
