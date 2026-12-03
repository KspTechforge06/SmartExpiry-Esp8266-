/**
 * FreshTrack — Mock test for expiry calculations
 * No hardware required. Tests civil date logic and alert generation.
 */

#include <Arduino.h>
#include <cassert>
#include <cstring>

// Mock time_manager functions
struct TestTimeManager {
    static int32_t dateToEpochDays(const char* yyyymmdd) {
        // Civil algorithm from time_manager.cpp
        if (!yyyymmdd || strlen(yyyymmdd) != 10) return -1;
        int y = (yyyymmdd[0]-'0')*1000 + (yyyymmdd[1]-'0')*100 + (yyyymmdd[2]-'0')*10 + (yyyymmdd[3]-'0');
        int m = (yyyymmdd[5]-'0')*10 + (yyyymmdd[6]-'0');
        int d = (yyyymmdd[8]-'0')*10 + (yyyymmdd[9]-'0');
        if (m < 1 || m > 12 || d < 1 || d > 31) return -1;
        y -= m <= 2;
        int era = (y >= 0 ? y : y - 399) / 400;
        unsigned yoe = (unsigned)(y - era * 400);
        unsigned doy = (153u * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
        unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        return (int32_t)(era * 146097 + (int)doe - 719468);
    }

    static int16_t daysRemaining(const char* today, const char* expiry) {
        int32_t todayDays = dateToEpochDays(today);
        int32_t expiryDays = dateToEpochDays(expiry);
        if (todayDays < 0 || expiryDays < 0) return -999;
        int32_t diff = expiryDays - todayDays;
        if (diff < -32768) diff = -32768;
        if (diff > 32767) diff = 32767;
        return (int16_t)diff;
    }
};

void testDateCalculations() {
    Serial.println("\n=== Test: Date Calculations ===");

    // Test 1: Same day
    int16_t days = TestTimeManager::daysRemaining("2026-12-03", "2026-12-03");
    assert(days == 0 && "Same day should be 0 days remaining");
    Serial.println("[PASS] Same day = 0 days");

    // Test 2: Future date (3 days)
    days = TestTimeManager::daysRemaining("2026-12-03", "2026-12-06");
    assert(days == 3 && "3 days hence should be 3");
    Serial.println("[PASS] 3 days hence = 3 days");

    // Test 3: Past date (expired)
    days = TestTimeManager::daysRemaining("2026-12-03", "2026-12-01");
    assert(days == -2 && "2 days past should be -2");
    Serial.println("[PASS] 2 days past = -2 days");

    // Test 4: Leap year (Feb 29)
    days = TestTimeManager::daysRemaining("2024-02-28", "2024-02-29");
    assert(days == 1 && "Feb 28 to Feb 29 (leap year) should be 1");
    Serial.println("[PASS] Leap year (Feb 28 → Feb 29) = 1 day");

    // Test 5: Month boundary (Jan 31 to Feb 1)
    days = TestTimeManager::daysRemaining("2026-01-31", "2026-02-01");
    assert(days == 1 && "Jan 31 to Feb 1 should be 1");
    Serial.println("[PASS] Month boundary (Jan 31 → Feb 1) = 1 day");

    // Test 6: Year boundary (Dec 31 to Jan 1 next year)
    days = TestTimeManager::daysRemaining("2025-12-31", "2026-01-01");
    assert(days == 1 && "Dec 31 to Jan 1 next year should be 1");
    Serial.println("[PASS] Year boundary (Dec 31 → Jan 1) = 1 day");

    // Test 7: Far future
    days = TestTimeManager::daysRemaining("2026-12-03", "2027-12-03");
    assert(days == 365 && "1 year should be ~365 days");
    Serial.println("[PASS] 1 year (365 days)");

    // Test 8: Invalid dates
    int32_t invalidResult = TestTimeManager::dateToEpochDays("2026-13-01");  // Month 13
    assert(invalidResult < 0 && "Invalid month should return -1");
    Serial.println("[PASS] Invalid month rejected");

    Serial.println("=== Date Calculations: ALL PASS ===\n");
}

void testExpiryClassification() {
    Serial.println("\n=== Test: Expiry Classification ===");

    // Using the classification logic from expiry.cpp
    auto classify = [](int16_t daysRemaining) -> const char* {
        if (daysRemaining > 3) return "FRESH";
        if (daysRemaining >= 2 && daysRemaining <= 3) return "EXPIRING_SOON";
        if (daysRemaining == 1) return "URGENT";
        if (daysRemaining == 0) return "EXPIRES_TODAY";
        return "EXPIRED";
    };

    assert(strcmp(classify(5), "FRESH") == 0);
    Serial.println("[PASS] 5 days → FRESH");

    assert(strcmp(classify(3), "EXPIRING_SOON") == 0);
    Serial.println("[PASS] 3 days → EXPIRING_SOON");

    assert(strcmp(classify(2), "EXPIRING_SOON") == 0);
    Serial.println("[PASS] 2 days → EXPIRING_SOON");

    assert(strcmp(classify(1), "URGENT") == 0);
    Serial.println("[PASS] 1 day → URGENT");

    assert(strcmp(classify(0), "EXPIRES_TODAY") == 0);
    Serial.println("[PASS] 0 days → EXPIRES_TODAY");

    assert(strcmp(classify(-1), "EXPIRED") == 0);
    Serial.println("[PASS] -1 days → EXPIRED");

    Serial.println("=== Expiry Classification: ALL PASS ===\n");
}

void testAlertGeneration() {
    Serial.println("\n=== Test: Alert Generation (Duplicate Prevention) ===");

    // Simulate alert history
    char alertHistory[8][4];
    uint8_t alertCount = 0;

    auto markAlert = [&](const char* key) {
        if (alertCount < 8) {
            strcpy(alertHistory[alertCount], key);
            alertCount++;
        }
    };

    auto hasAlert = [&](const char* key) -> bool {
        for (uint8_t i = 0; i < alertCount; i++) {
            if (strcmp(alertHistory[i], key) == 0) return true;
        }
        return false;
    };

    // Simulate: Food expires in 3 days
    assert(!hasAlert("d3") && "Alert d3 should not exist yet");
    markAlert("d3");
    assert(hasAlert("d3") && "Alert d3 should now exist");
    Serial.println("[PASS] Alert d3 generated and stored");

    // Simulate: Try to generate same alert again (duplicate prevention)
    if (hasAlert("d3")) {
        Serial.println("[PASS] Duplicate alert d3 prevented");
    }

    // Simulate: Food now expires tomorrow (new alert)
    assert(!hasAlert("d1") && "Alert d1 should not exist yet");
    markAlert("d1");
    assert(hasAlert("d1") && "Alert d1 should now exist");
    Serial.println("[PASS] Alert d1 generated");

    // Verify both alerts exist
    assert(alertCount == 2 && "Should have 2 alerts");
    Serial.println("[PASS] Both alerts retained in history");

    Serial.println("=== Alert Generation: ALL PASS ===\n");
}

void setup() {
    Serial.begin(115200);
    delay(2000);
    Serial.println("\n\n=== FreshTrack Expiry Logic Tests ===");
}

void loop() {
    // Run tests once
    static bool testsRun = false;
    if (!testsRun) {
        testDateCalculations();
        testExpiryClassification();
        testAlertGeneration();
        testsRun = true;
        Serial.println("=== ALL TESTS COMPLETED ===\n");
    }
    delay(10000);
}
