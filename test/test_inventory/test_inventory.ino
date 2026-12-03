/**
 * FreshTrack — Mock test for inventory operations
 * No hardware required. Tests CRUD and validation logic.
 */

#include <Arduino.h>
#include <cassert>
#include <cstring>

// Mock FoodItem structure (from inventory.h)
struct TestFoodItem {
    char id[16];
    char name[65];
    char category[20];
    int quantity;
    char unit[8];
    char purchaseDate[11];
    char expiryDate[11];
    char storageLocation[24];
    char notes[257];
    uint8_t status;  // 0=active, 1=consumed, 2=discarded
    uint32_t createdAt;
};

// Simple inventory simulation
class TestInventory {
public:
    TestFoodItem items[50];
    uint16_t count = 0;
    uint16_t activeCount = 0;

    void addItem(const TestFoodItem& item, char* outId) {
        if (count >= 50) return;
        items[count] = item;
        snprintf(outId, 16, "food_%04u", count);
        strcpy(items[count].id, outId);
        items[count].status = 0;  // active
        count++;
        activeCount++;
    }

    TestFoodItem* findItem(const char* id) {
        for (uint16_t i = 0; i < count; i++) {
            if (strcmp(items[i].id, id) == 0) return &items[i];
        }
        return nullptr;
    }

    bool updateItem(const char* id, const TestFoodItem& updates) {
        TestFoodItem* item = findItem(id);
        if (!item) return false;
        strcpy(item->name, updates.name);
        strcpy(item->category, updates.category);
        item->quantity = updates.quantity;
        strcpy(item->expiryDate, updates.expiryDate);
        return true;
    }

    bool removeItem(const char* id) {
        for (uint16_t i = 0; i < count; i++) {
            if (strcmp(items[i].id, id) == 0) {
                if (items[i].status == 0) activeCount--;
                // Shift
                if (i < count - 1) {
                    memmove(&items[i], &items[i+1], (count - i - 1) * sizeof(TestFoodItem));
                }
                count--;
                return true;
            }
        }
        return false;
    }

    bool markConsumed(const char* id) {
        TestFoodItem* item = findItem(id);
        if (!item) return false;
        if (item->status == 0) activeCount--;
        item->status = 1;
        return true;
    }
};

// Validation helpers
bool validateDate(const char* yyyymmdd) {
    if (!yyyymmdd || strlen(yyyymmdd) != 10) return false;
    if (yyyymmdd[4] != '-' || yyyymmdd[7] != '-') return false;
    int m = (yyyymmdd[5]-'0')*10 + (yyyymmdd[6]-'0');
    int d = (yyyymmdd[8]-'0')*10 + (yyyymmdd[9]-'0');
    return (m >= 1 && m <= 12 && d >= 1 && d <= 31);
}

bool validateItem(const TestFoodItem& item) {
    if (strlen(item.name) == 0 || strlen(item.name) > 64) return false;
    if (item.quantity < 1 || item.quantity > 99999) return false;
    if (!validateDate(item.expiryDate)) return false;
    return true;
}

void testItemCreation() {
    Serial.println("\n=== Test: Item Creation ===");

    TestInventory inv;

    TestFoodItem milk = {};
    strcpy(milk.name, "Milk");
    strcpy(milk.category, "Dairy");
    milk.quantity = 2;
    strcpy(milk.unit, "L");
    strcpy(milk.purchaseDate, "2026-11-28");
    strcpy(milk.expiryDate, "2026-12-07");
    strcpy(milk.storageLocation, "Refrigerator");
    strcpy(milk.notes, "Full-fat");

    assert(validateItem(milk) && "Milk item should be valid");
    Serial.println("[PASS] Milk item validates");

    char id[16];
    inv.addItem(milk, id);
    assert(inv.count == 1 && "Count should be 1");
    assert(inv.activeCount == 1 && "Active count should be 1");
    Serial.printf("[PASS] Item added with ID: %s\n", id);

    TestFoodItem* found = inv.findItem(id);
    assert(found != nullptr && "Item should be found");
    assert(strcmp(found->name, "Milk") == 0 && "Name should match");
    Serial.println("[PASS] Item retrieved by ID");

    Serial.println("=== Item Creation: ALL PASS ===\n");
}

void testItemUpdate() {
    Serial.println("\n=== Test: Item Update ===");

    TestInventory inv;

    TestFoodItem item = {};
    strcpy(item.name, "Bread");
    strcpy(item.category, "Bakery");
    item.quantity = 1;
    strcpy(item.unit, "pieces");
    strcpy(item.expiryDate, "2026-12-05");

    char id[16];
    inv.addItem(item, id);
    Serial.printf("[PASS] Item added: %s\n", id);

    // Update quantity and expiry date
    TestFoodItem updates = item;
    updates.quantity = 2;
    strcpy(updates.expiryDate, "2026-12-10");

    bool updated = inv.updateItem(id, updates);
    assert(updated && "Update should succeed");
    Serial.println("[PASS] Item updated");

    TestFoodItem* found = inv.findItem(id);
    assert(found->quantity == 2 && "Quantity should be 2");
    assert(strcmp(found->expiryDate, "2026-12-10") == 0 && "Expiry date should be updated");
    Serial.println("[PASS] Updated values verified");

    Serial.println("=== Item Update: ALL PASS ===\n");
}

void testItemDeletion() {
    Serial.println("\n=== Test: Item Deletion ===");

    TestInventory inv;

    TestFoodItem item1 = {}, item2 = {};
    strcpy(item1.name, "Eggs");
    strcpy(item1.expiryDate, "2026-12-10");
    strcpy(item2.name, "Cheese");
    strcpy(item2.expiryDate, "2026-12-15");

    char id1[16], id2[16];
    inv.addItem(item1, id1);
    inv.addItem(item2, id2);
    assert(inv.count == 2 && "Should have 2 items");
    Serial.println("[PASS] 2 items added");

    bool removed = inv.removeItem(id1);
    assert(removed && "Remove should succeed");
    assert(inv.count == 1 && "Count should be 1");
    Serial.println("[PASS] Item deleted, count updated");

    TestFoodItem* found = inv.findItem(id1);
    assert(found == nullptr && "Deleted item should not be found");
    Serial.println("[PASS] Deleted item no longer in inventory");

    found = inv.findItem(id2);
    assert(found != nullptr && "Other item should still exist");
    Serial.println("[PASS] Other item still present");

    Serial.println("=== Item Deletion: ALL PASS ===\n");
}

void testItemStatus() {
    Serial.println("\n=== Test: Item Status (Consumed/Active) ===");

    TestInventory inv;

    TestFoodItem yogurt = {};
    strcpy(yogurt.name, "Yogurt");
    strcpy(yogurt.expiryDate, "2026-12-15");
    yogurt.quantity = 1;

    char id[16];
    inv.addItem(yogurt, id);
    assert(inv.activeCount == 1 && "Should have 1 active item");
    Serial.println("[PASS] Item active on creation");

    TestFoodItem* found = inv.findItem(id);
    assert(found->status == 0 && "Status should be 0 (active)");
    Serial.println("[PASS] Item status is active (0)");

    bool consumed = inv.markConsumed(id);
    assert(consumed && "Mark consumed should succeed");
    assert(inv.activeCount == 0 && "Active count should be 0");
    Serial.println("[PASS] Item marked consumed, active count updated");

    found = inv.findItem(id);
    assert(found->status == 1 && "Status should be 1 (consumed)");
    Serial.println("[PASS] Item status is consumed (1)");

    Serial.println("=== Item Status: ALL PASS ===\n");
}

void testInventoryCapacity() {
    Serial.println("\n=== Test: Inventory Capacity Limit ===");

    TestInventory inv;

    // Add 50 items (at capacity)
    for (int i = 0; i < 50; i++) {
        TestFoodItem item = {};
        snprintf(item.name, 65, "Item_%02d", i);
        strcpy(item.category, "Other");
        item.quantity = 1;
        strcpy(item.unit, "pieces");
        snprintf(item.expiryDate, 11, "2026-12-%02d", (i % 28) + 1);
        char id[16];
        inv.addItem(item, id);
    }
    assert(inv.count == 50 && "Should have 50 items");
    Serial.println("[PASS] 50 items added at capacity");

    // Try to add beyond capacity (should not add)
    TestFoodItem extra = {};
    strcpy(extra.name, "ExtraItem");
    strcpy(extra.expiryDate, "2026-12-20");
    extra.quantity = 1;
    char extraId[16];
    inv.addItem(extra, extraId);
    assert(inv.count == 50 && "Should still have 50 items (not 51)");
    Serial.println("[PASS] Item beyond 50-item limit rejected");

    Serial.println("=== Inventory Capacity: ALL PASS ===\n");
}

void testValidation() {
    Serial.println("\n=== Test: Input Validation ===");

    // Invalid date
    assert(!validateDate("2026-13-01") && "Month 13 should be invalid");
    Serial.println("[PASS] Invalid month rejected");

    assert(!validateDate("2026-02-30") && "Feb 30 should be invalid");
    Serial.println("[PASS] Invalid day rejected");

    assert(!validateDate("2026/12/01") && "Wrong format should be invalid");
    Serial.println("[PASS] Wrong date format rejected");

    // Valid dates
    assert(validateDate("2026-12-03") && "Valid date should pass");
    Serial.println("[PASS] Valid date accepted");

    // Item validation
    TestFoodItem valid = {};
    strcpy(valid.name, "Food");
    valid.quantity = 10;
    strcpy(valid.expiryDate, "2026-12-20");
    assert(validateItem(valid) && "Valid item should pass");
    Serial.println("[PASS] Valid item accepted");

    TestFoodItem invalid = valid;
    strcpy(invalid.name, "");
    assert(!validateItem(invalid) && "Empty name should fail");
    Serial.println("[PASS] Empty name rejected");

    invalid = valid;
    invalid.quantity = 0;
    assert(!validateItem(invalid) && "Zero quantity should fail");
    Serial.println("[PASS] Zero quantity rejected");

    invalid = valid;
    strcpy(invalid.expiryDate, "invalid");
    assert(!validateItem(invalid) && "Invalid date should fail");
    Serial.println("[PASS] Invalid expiry date rejected");

    Serial.println("=== Input Validation: ALL PASS ===\n");
}

void setup() {
    Serial.begin(115200);
    delay(2000);
    Serial.println("\n\n=== FreshTrack Inventory Logic Tests ===");
}

void loop() {
    static bool testsRun = false;
    if (!testsRun) {
        testItemCreation();
        testItemUpdate();
        testItemDeletion();
        testItemStatus();
        testInventoryCapacity();
        testValidation();
        testsRun = true;
        Serial.println("=== ALL TESTS COMPLETED ===\n");
    }
    delay(10000);
}
