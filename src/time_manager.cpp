/**
 * FreshTrack — Time manager (NTP + browser sync, no RTC)
 *
 * Strategy:
 *  - On boot, time is INVALID (after power loss we cannot know elapsed time).
 *  - If Wi-Fi connects, request NTP sync via configTime(); resolution is asynchronous.
 *  - Dashboard can POST /api/time/sync with a Unix timestamp from the browser.
 *  - After first successful sync, time_t + millis() offset tracks wall time until reboot.
 */
#include "time_manager.h"
#include "storage.h"
#include "settings.h"
#include <time.h>
#include <sys/time.h>
#include <ESP8266WiFi.h>

TimeManager timeManager;

// Offset applied to the ESP8266 internal clock (millis) to get Unix time.
// We re-anchor this whenever a sync succeeds.
static uint32_t _anchorMillis = 0;
static time_t   _anchorUnix = 0;

static const char* TAG = "TIME";

void TimeManager::begin() {
    _bootMillis = millis();
    _state.valid = false;
    _state.lastSyncUnix = 0;
    _state.lastSyncSource[0] = '\0';
    _state.ntpAvailable = false;
    // Set timezone to IST so configTime/NTP yields local handling via TZ info.
    setenv("TZ", "IST-5:30", 1);
    tzset();
}

void TimeManager::requestNtpSync() {
    // configTime is non-blocking; sntp is polled in loop()/via ntpSucceeded()
    configTime(TZ_OFFSET_SECONDS, 0, NTP_SERVER_1, NTP_SERVER_2, NTP_SERVER_3);
    _ntpStartMillis = millis();
    _lastNtpAttempt = millis();
    Serial.println(F("[TIME] NTP sync requested"));
}

bool TimeManager::ntpSucceeded() {
    time_t now = time(nullptr);
    if (now > 1000000000UL) {  // post-2001 sanity
        if (!_state.valid) {
            _anchorUnix = now;
            _anchorMillis = millis();
            _state.valid = true;
            _state.ntpAvailable = true;
            _state.lastSyncUnix = (uint32_t)now;
            strlcpy(_state.lastSyncSource, "ntp", sizeof(_state.lastSyncSource));
            Serial.printf_P(PSTR("[TIME] NTP synced: %u\n"), (uint32_t)now);
        }
        return true;
    }
    return false;
}

void TimeManager::loop() {
    uint32_t now = millis();

    // Retry NTP periodically while Wi-Fi is up
    if (WiFi.status() == WL_CONNECTED) {
        if (!_state.valid || (now - _lastNtpAttempt) > NTP_RESYNC_MS) {
            if (!_state.ntpAvailable) requestNtpSync();
        }
        if (_state.valid) ntpSucceeded(); // keeps anchor fresh
    }

    // Check for async NTP resolution
    if (!_state.valid && _ntpStartMillis != 0 &&
        WiFi.status() == WL_CONNECTED && (now - _ntpStartMillis) < 30000UL) {
        ntpSucceeded();
    }
}

bool TimeManager::syncFromBrowser(uint32_t unixTimestamp, int16_t tzOffsetMinutes) {
    if (unixTimestamp < 1000000000UL) return false;  // sanity: after Sep 2001
    (void)tzOffsetMinutes;
    struct timeval tv;
    tv.tv_sec = unixTimestamp;
    tv.tv_usec = 0;
    settimeofday(&tv, nullptr);

    _anchorUnix = unixTimestamp;
    _anchorMillis = millis();
    _state.valid = true;
    _state.lastSyncUnix = unixTimestamp;
    strlcpy(_state.lastSyncSource, "browser", sizeof(_state.lastSyncSource));
    Serial.printf_P(PSTR("[TIME] Browser sync OK: %u\n"), unixTimestamp);
    return true;
}

uint32_t TimeManager::nowUnix() const {
    if (!_state.valid) return 0;
    return (uint32_t)time(nullptr);
}

bool TimeManager::getLocalDate(char* out, size_t len) const {
    if (!_state.valid) return false;
    time_t now = time(nullptr) + TZ_OFFSET_SECONDS;
    struct tm tmnow;
    gmtime_r(&now, &tmnow);
    snprintf(out, len, "%04d-%02d-%02d",
             tmnow.tm_year + 1900, tmnow.tm_mon + 1, tmnow.tm_mday);
    return true;
}

int32_t TimeManager::dateToEpochDays(const char* yyyymmdd) {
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

bool TimeManager::daysRemaining(const char* expiryDate, int16_t& daysOut) const {
    if (!_state.valid) return false;
    int32_t expiryDays = dateToEpochDays(expiryDate);
    if (expiryDays < 0) return false;
    char today[11];
    if (!getLocalDate(today, sizeof(today))) return false;
    int32_t todayDays = dateToEpochDays(today);
    if (todayDays < 0) return false;
    int32_t diff = expiryDays - todayDays;
    if (diff < -32768) diff = -32768;
    if (diff > 32767) diff = 32767;
    daysOut = (int16_t)diff;
    return true;
}
