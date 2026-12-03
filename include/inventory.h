/**
 * FreshTrack — Food item model and inventory manager
 */
#ifndef INVENTORY_H
#define INVENTORY_H

#include <ArduinoJson.h>
#include "config.h"

// Expiry status computed by the expiry engine
enum ExpiryStatus : uint8_t {
    STATUS_FRESH = 0,       // > 3 days remaining
    STATUS_EXPIRING_SOON,  // 2-3 days
    STATUS_URGENT,         // 1 day
    STATUS_EXPIRES_TODAY,  // 0 days
    STATUS_EXPIRED,        // < 0 days
    STATUS_CONSUMED,       // removed by user
    STATUS_DISCARDED,      // wasted
    STATUS_UNKNOWN_TIME    // time not valid; cannot compute
};

// Item lifecycle status (as stored)
enum ItemStatus : uint8_t {
    ITEM_ACTIVE = 0,
    ITEM_CONSUMED,
    ITEM_DISCARDED
};

struct FoodItem {
    char id[16];
    char name[MAX_NAME_LEN + 1];
    char category[20];
    int  quantity;                 // 0 - 99999
    char unit[8];                  // pieces|packets|g|kg|ml|L
    char purchaseDate[11];         // YYYY-MM-DD
    char expiryDate[11];           // YYYY-MM-DD
    char storageLocation[24];
    char notes[MAX_NOTES_LEN + 1];
    uint8_t status;                // ItemStatus
    uint32_t createdAt;            // Unix timestamp
    char alertHistory[MAX_ALERT_HISTORY_PER_ITEM][4]; // e.g. "d3","d1","d0","ex"
    uint8_t alertCount;
};

struct InventoryStats {
    uint16_t totalActive;
    uint16_t fresh;
    uint16_t expiringSoon;
    uint16_t urgent;
    uint16_t expiresToday;
    uint16_t expired;
    uint16_t consumedAllTime;
    uint16_t discardedAllTime;
    uint16_t totalAllTime;
};

class Inventory {
public:
    void begin();
    bool loadFromJson(JsonDocument& doc);   // used by storage + import
    bool addItem(const FoodItem& item, char* outId, size_t outIdLen);
    bool updateItem(const char* id, const FoodItem& item);
    bool removeItem(const char* id);
    FoodItem* findItem(const char* id);
    FoodItem* getItemAt(uint16_t index);
    bool markConsumed(const char* id);
    bool markDiscarded(const char* id);
    uint16_t activeCount() const { return _activeCount; }
    uint16_t totalCount() const { return _count; }
    bool hasAlertBeenSent(const FoodItem& item, const char* alertKey) const;
    void markAlertSent(FoodItem& item, const char* alertKey);
    void computeStats(InventoryStats& stats, bool timeValid) const;
    void clearAll();
    void toJson(JsonDocument& doc, bool includeInactive = true) const;

private:
    FoodItem _items[MAX_FOOD_ITEMS];
    uint16_t _count = 0;       // total stored (active + consumed/discarded kept until pruned)
    uint16_t _activeCount = 0;
    uint16_t _nextSeq = 1;
    void _recountActive();
    void _generateId(char* buf, size_t len);
    void _writeHistory(const char* action, const char* id, const char* name);
};

// Validation helpers shared with web_server
bool validateItem(const FoodItem& item, String& errOut);
bool parseDate(const char* yyyymmdd, uint16_t& y, uint8_t& m, uint8_t& d);
bool dateIsValid(const char* yyyymmdd);

#endif // INVENTORY_H
