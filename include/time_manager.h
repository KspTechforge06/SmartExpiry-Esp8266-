/**
 * FreshTrack — Time management (NTP + browser sync, no RTC)
 */
#ifndef TIME_MANAGER_H
#define TIME_MANAGER_H

#include <Arduino.h>
#include "config.h"

struct TimeState {
    bool valid;             // true once NTP or browser sync succeeded after power-on
    uint32_t lastSyncUnix;  // informational only
    char lastSyncSource[12]; // "ntp" | "browser"
    bool ntpAvailable;
};

class TimeManager {
public:
    void begin();
    void loop();                        // called from main loop; non-blocking
    bool isValid() const { return _state.valid; }
    // Synchronize from browser timestamp (Unix seconds, timezone offset minutes)
    bool syncFromBrowser(uint32_t unixTimestamp, int16_t tzOffsetMinutes);
    void requestNtpSync();              // arm configTime(); resolution is async
    bool ntpSucceeded();
    uint32_t nowUnix() const;           // current Unix timestamp (valid only if isValid())
    // Local date as YYYY-MM-DD (returns false if time invalid)
    bool getLocalDate(char* out, size_t len) const;
    // Days between today and expiryDate (positive = future). False if time invalid.
    bool daysRemaining(const char* expiryDate, int16_t& daysOut) const;
    // Convert "YYYY-MM-DD" to days-since-epoch
    static int32_t dateToEpochDays(const char* yyyymmdd);
    void getState(TimeState& out) const { out = _state; }
    uint32_t getBootMillis() const { return _bootMillis; }

private:
    TimeState _state;
    uint32_t _lastNtpAttempt = 0;
    uint32_t _ntpStartMillis = 0;
    uint32_t _bootMillis = 0;
};

extern TimeManager timeManager;

#endif // TIME_MANAGER_H
