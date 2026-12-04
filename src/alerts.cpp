/**
 * FreshTrack — Alerts: buzzer patterns, LEDs, notifications
 */
#include "alerts.h"
#include "expiry.h"
#include "storage.h"
#include "time_manager.h"
#include <cstring>

AlertManager alerts;

static const char* TAG = "ALERTS";

void AlertManager::begin() {
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);

    _muted = false;
    _testing = false;
    _beepsRemaining = 0;

    Serial.println(F("[ALERTS] Initialized (buzzer only, no LEDs)"));
}

void AlertManager::loop() {
    uint32_t now = millis();

    // ===== Buzzer pattern engine =====
    if (_beepsRemaining > 0) {
        if (!_buzzerOn && !_inGap) {
            // Start a beep
            if (!_muted && !_inQuietHours()) {
                _buzzerSet(true);
                _beepStart = now;
                _buzzerOn = true;
            } else {
                _beepsRemaining--;
                _inGap = true;
                _gapStart = now;
            }
        } else if (_buzzerOn) {
            // Check if beep duration exceeded
            uint32_t beepDuration = _longBeep ? BEEP_LONG_MS : BEEP_SHORT_MS;
            if ((now - _beepStart) >= beepDuration) {
                _buzzerSet(false);
                _buzzerOn = false;
                _inGap = true;
                _gapStart = now;
            }
        } else if (_inGap) {
            // Check if gap duration exceeded
            if ((now - _gapStart) >= BEEP_GAP_MS) {
                _inGap = false;
                _beepsRemaining--;
                if (_beepsRemaining == 0) {
                    _lastPatternEnd = now;
                }
            }
        }
    }
}

void AlertManager::mute(bool m) {
    _muted = m;
    Serial.printf_P(PSTR("[ALERTS] Buzzer %s\n"), m ? "muted" : "unmuted");
}

void AlertManager::testBuzzer() {
    _beepsRemaining = 2;
    _beepsTotal = 2;
    _longBeep = false;
    _testing = true;
    Serial.println(F("[ALERTS] Test buzzer: 2 beeps"));
}

void AlertManager::playPattern(uint8_t beeps, bool longBeep) {
    // Throttle: don't play patterns too close together
    if ((millis() - _lastPatternEnd) < PATTERN_SPACING_MS) {
        return;
    }
    _beepsRemaining = beeps;
    _beepsTotal = beeps;
    _longBeep = longBeep;
    _testing = false;
    _inGap = false;
    Serial.printf_P(PSTR("[ALERTS] Pattern: %u %s beeps\n"), beeps, longBeep ? "long" : "short");
}

void AlertManager::setQuietHours(uint8_t fromHour, uint8_t toHour) {
    _quietFrom = fromHour;
    _quietTo = toHour;
    Serial.printf_P(PSTR("[ALERTS] Quiet hours: %02u:00 to %02u:00\n"), fromHour, toHour);
}

void AlertManager::raiseExpiryAlert(const char* foodName, int16_t days, ExpiryStatus st) {
    char msg[100];
    const char* title = "";
    if (days >= 2 && days <= 3) {
        title = "Expiring Soon";
        playPattern(1, false);
    } else if (days == 1) {
        title = "Urgent";
        playPattern(2, false);
    } else if (days <= 0) {
        title = "Expired";
        playPattern(3, true);
    }
    snprintf(msg, sizeof(msg), "%s — %d days remaining", foodName, days);
    storage.appendNotification("expiry", title, msg, nullptr, 0);
}

void AlertManager::updateLeds(uint8_t severity, bool wifiState, bool apMode, bool wifiConnecting) {
    // LEDs removed - all functionality now button/buzzer based
    (void)severity;
    (void)wifiState;
    (void)apMode;
    (void)wifiConnecting;
}

void AlertManager::allLedsOff() {
    // No LEDs to turn off
}

bool AlertManager::_inQuietHours() const {
    if (!timeManager.isValid()) return false;
    char dateStr[11];
    if (!timeManager.getLocalDate(dateStr, sizeof(dateStr))) return false;
    // Extract hour from local time
    time_t now = time(nullptr) + TZ_OFFSET_SECONDS;
    struct tm tm;
    gmtime_r(&now, &tm);
    uint8_t hour = tm.tm_hour;

    if (_quietFrom <= _quietTo) {
        return hour >= _quietFrom && hour < _quietTo;
    } else {  // Wraps around midnight
        return hour >= _quietFrom || hour < _quietTo;
    }
}

void AlertManager::_buzzerSet(bool on) {
    if (!BUZZER_ENABLED) return;
    digitalWrite(PIN_BUZZER, on ? HIGH : LOW);
}
