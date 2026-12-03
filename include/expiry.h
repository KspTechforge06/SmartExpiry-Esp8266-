/**
 * FreshTrack — Expiry monitoring engine
 */
#ifndef EXPIRY_H
#define EXPIRY_H

#include "config.h"
#include "inventory.h"
#include "time_manager.h"

class ExpiryEngine {
public:
    void begin();
    void loop();   // checks every INTERVAL_EXPIRY_CHECK_MS; also forceCheck() after events
    void forceCheck();
    // Compute status for one item given remaining days (or unknown if !timeValid)
    static ExpiryStatus classify(int16_t daysRemaining);
    static const char* statusLabel(ExpiryStatus s);
    static uint32_t statusColor(ExpiryStatus s);  // 0xRRGGBB for frontend
    // Find the single most urgent item (for OLED alert screen)
    const FoodItem* mostUrgentItem() const;
    // Overall system severity for LEDs: 0 ok, 1 soon, 2 urgent, 3 expired, 4 invalid time
    uint8_t systemSeverity() const;

private:
    uint32_t _lastCheck = 0;
    void _processItem(FoodItem& item, int16_t days);
    // Returns true if a new alert was raised (for notification + buzzer)
    bool _raiseAlertIfNew(FoodItem& item, const char* key, int16_t days);
    ExpiryStatus _worst = STATUS_FRESH;
    void _updateWorst();

    friend class ExpiryEngine;
};

extern ExpiryEngine expiryEngine;
extern class Inventory inventory;
extern class TimeManager timeManager;

#endif // EXPIRY_H
