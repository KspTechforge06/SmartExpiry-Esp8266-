/**
 * FreshTrack — Food inventory CRUD
 */
#include "inventory.h"
#include "storage.h"
#include "time_manager.h"
#include <cstring>

Inventory inventory;

static const char* TAG = "INVENTORY";

// Category list
static const char* CATEGORIES[] = {
    "Dairy", "Bakery", "Fruits", "Vegetables", "Meat", 
    "Beverages", "Packaged foods", "Frozen foods", "Grains", "Other"
};

void Inventory::begin() {
    clearAll();
    JsonDocument doc;
    if (storage.readJson(FS_INVENTORY_FILE, doc)) {
        loadFromJson(doc);
    }
    Serial.printf_P(PSTR("[INVENTORY] Loaded %u items\n"), _count);
}

bool Inventory::loadFromJson(JsonDocument& doc) {
    JsonArray items = doc["items"];
    _count = 0;
    _activeCount = 0;
    _nextSeq = 1;

    for (JsonObject jo : items) {
        if (_count >= MAX_FOOD_ITEMS) break;
        FoodItem& item = _items[_count];
        strlcpy(item.id, jo["id"].as<const char*>(), sizeof(item.id));
        strlcpy(item.name, jo["name"].as<const char*>(), sizeof(item.name));
        strlcpy(item.category, jo["category"].as<const char*>(), sizeof(item.category));
        item.quantity = jo["quantity"];
        strlcpy(item.unit, jo["unit"].as<const char*>(), sizeof(item.unit));
        strlcpy(item.purchaseDate, jo["purchaseDate"].as<const char*>(), sizeof(item.purchaseDate));
        strlcpy(item.expiryDate, jo["expiryDate"].as<const char*>(), sizeof(item.expiryDate));
        strlcpy(item.storageLocation, jo["storageLocation"].as<const char*>(), sizeof(item.storageLocation));
        strlcpy(item.notes, jo["notes"].as<const char*>(), sizeof(item.notes));
        item.status = jo["status"];
        item.createdAt = jo["createdAt"];
        item.alertCount = 0;

        if (item.status == ITEM_ACTIVE) _activeCount++;
        _count++;
    }
    _recountActive();
    return true;
}

bool Inventory::addItem(const FoodItem& item, char* outId, size_t outIdLen) {
    if (_count >= MAX_FOOD_ITEMS) {
        Serial.println(F("[INVENTORY] Max items reached"));
        return false;
    }

    FoodItem& slot = _items[_count];
    slot = item;
    _generateId(slot.id, sizeof(slot.id));
    slot.status = ITEM_ACTIVE;
    slot.createdAt = timeManager.nowUnix();
    slot.alertCount = 0;

    strlcpy(outId, slot.id, outIdLen);
    _count++;
    _activeCount++;

    _writeHistory("add", slot.id, slot.name);
    Serial.printf_P(PSTR("[INVENTORY] Added item: %s (%s)\n"), slot.name, slot.id);
    return true;
}

bool Inventory::updateItem(const char* id, const FoodItem& item) {
    FoodItem* found = findItem(id);
    if (!found) return false;

    strlcpy(found->name, item.name, sizeof(found->name));
    strlcpy(found->category, item.category, sizeof(found->category));
    found->quantity = item.quantity;
    strlcpy(found->unit, item.unit, sizeof(found->unit));
    strlcpy(found->purchaseDate, item.purchaseDate, sizeof(found->purchaseDate));
    strlcpy(found->expiryDate, item.expiryDate, sizeof(found->expiryDate));
    strlcpy(found->storageLocation, item.storageLocation, sizeof(found->storageLocation));
    strlcpy(found->notes, item.notes, sizeof(found->notes));

    _writeHistory("update", id, found->name);
    Serial.printf_P(PSTR("[INVENTORY] Updated: %s\n"), id);
    return true;
}

bool Inventory::removeItem(const char* id) {
    for (uint16_t i = 0; i < _count; i++) {
        if (strcmp(_items[i].id, id) == 0) {
            _writeHistory("delete", id, _items[i].name);
            // Shift
            if (i < _count - 1) {
                memmove(&_items[i], &_items[i+1], (_count - i - 1) * sizeof(FoodItem));
            }
            _count--;
            _recountActive();
            return true;
        }
    }
    return false;
}

FoodItem* Inventory::findItem(const char* id) {
    for (uint16_t i = 0; i < _count; i++) {
        if (strcmp(_items[i].id, id) == 0) {
            return &_items[i];
        }
    }
    return nullptr;
}

FoodItem* Inventory::getItemAt(uint16_t index) {
    if (index >= _count) return nullptr;
    return &_items[index];
}

bool Inventory::markConsumed(const char* id) {
    FoodItem* found = findItem(id);
    if (!found) return false;
    found->status = ITEM_CONSUMED;
    _recountActive();
    _writeHistory("consumed", id, found->name);
    return true;
}

bool Inventory::markDiscarded(const char* id) {
    FoodItem* found = findItem(id);
    if (!found) return false;
    found->status = ITEM_DISCARDED;
    _recountActive();
    _writeHistory("discarded", id, found->name);
    return true;
}

bool Inventory::hasAlertBeenSent(const FoodItem& item, const char* alertKey) const {
    for (uint8_t i = 0; i < item.alertCount && i < MAX_ALERT_HISTORY_PER_ITEM; i++) {
        if (strcmp(item.alertHistory[i], alertKey) == 0) {
            return true;
        }
    }
    return false;
}

void Inventory::markAlertSent(FoodItem& item, const char* alertKey) {
    if (item.alertCount < MAX_ALERT_HISTORY_PER_ITEM) {
        strlcpy(item.alertHistory[item.alertCount], alertKey, sizeof(item.alertHistory[0]));
        item.alertCount++;
    }
}

void Inventory::computeStats(InventoryStats& stats, bool timeValid) const {
    memset(&stats, 0, sizeof(stats));
    
    for (uint16_t i = 0; i < _count; i++) {
        const FoodItem& item = _items[i];
        
        // Count by status
        if (item.status == ITEM_ACTIVE) {
            stats.totalActive++;
            
            // If time is valid, calculate expiry stats
            if (timeValid) {
                int16_t days = 0;
                if (timeManager.daysRemaining(item.expiryDate, days)) {
                    if (days > 3) {
                        stats.fresh++;
                    } else if (days >= 2 && days <= 3) {
                        stats.expiringSoon++;
                    } else if (days == 1) {
                        stats.urgent++;
                    } else if (days == 0) {
                        stats.expiresToday++;
                    } else if (days < 0) {
                        stats.expired++;
                    }
                }
            }
        } else if (item.status == ITEM_CONSUMED) {
            stats.consumedAllTime++;
        } else if (item.status == ITEM_DISCARDED) {
            stats.discardedAllTime++;
        }
        stats.totalAllTime++;
    }
}

void Inventory::clearAll() {
    memset(_items, 0, sizeof(_items));
    _count = 0;
    _activeCount = 0;
    _nextSeq = 1;
}

void Inventory::toJson(JsonDocument& doc, bool includeInactive) const {
    JsonArray arr = doc.createNestedArray("items");
    for (uint16_t i = 0; i < _count; i++) {
        const FoodItem& item = _items[i];
        if (!includeInactive && item.status != ITEM_ACTIVE) continue;

        JsonObject o = arr.createNestedObject();
        o["id"] = item.id;
        o["name"] = item.name;
        o["category"] = item.category;
        o["quantity"] = item.quantity;
        o["unit"] = item.unit;
        o["purchaseDate"] = item.purchaseDate;
        o["expiryDate"] = item.expiryDate;
        o["storageLocation"] = item.storageLocation;
        o["notes"] = item.notes;
        o["status"] = item.status;
        o["createdAt"] = item.createdAt;
    }
}

void Inventory::_recountActive() {
    _activeCount = 0;
    for (uint16_t i = 0; i < _count; i++) {
        if (_items[i].status == ITEM_ACTIVE) _activeCount++;
    }
}

void Inventory::_generateId(char* buf, size_t len) {
    snprintf(buf, len, "food_%04u", _nextSeq++);
}

void Inventory::_writeHistory(const char* action, const char* id, const char* name) {
    storage.appendHistory(action, id, name);
}

// Validation helpers
bool validateItem(const FoodItem& item, String& errOut) {
    if (strlen(item.name) == 0) {
        errOut = "Name required";
        return false;
    }
    if (strlen(item.name) > MAX_NAME_LEN) {
        errOut = "Name too long";
        return false;
    }
    if (item.quantity < 0 || item.quantity > 99999) {
        errOut = "Invalid quantity";
        return false;
    }
    if (!dateIsValid(item.expiryDate)) {
        errOut = "Invalid expiry date";
        return false;
    }
    return true;
}

bool parseDate(const char* yyyymmdd, uint16_t& y, uint8_t& m, uint8_t& d) {
    if (!yyyymmdd || strlen(yyyymmdd) != 10) return false;
    y = (yyyymmdd[0]-'0')*1000 + (yyyymmdd[1]-'0')*100 + (yyyymmdd[2]-'0')*10 + (yyyymmdd[3]-'0');
    m = (yyyymmdd[5]-'0')*10 + (yyyymmdd[6]-'0');
    d = (yyyymmdd[8]-'0')*10 + (yyyymmdd[9]-'0');
    return (m >= 1 && m <= 12 && d >= 1 && d <= 31);
}

bool dateIsValid(const char* yyyymmdd) {
    uint16_t y;
    uint8_t m, d;
    return parseDate(yyyymmdd, y, m, d);
}
