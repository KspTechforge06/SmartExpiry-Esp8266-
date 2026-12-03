/**
 * FreshTrack — Alerts: notification manager, buzzer patterns, LED indicators
 */
#ifndef ALERTS_H
#define ALERTS_H

#include "config.h"
#include "inventory.h"

class AlertManager {
public:
    void begin();
    void loop();   // non-blocking buzzer pattern engine + LED updates

    // Buzzer
    void mute(bool m);
    bool isMuted() const { return _muted; }
    void testBuzzer();               // one pattern for testing
    void playPattern(uint8_t beeps, bool longBeep);
    void setQuietHours(uint8_t fromHour, uint8_t toHour);
    void raiseExpiryAlert(const char* foodName, int16_t days, ExpiryStatus st);
    bool envAlertPending() const { return _envAlertPending; }
    void clearEnvAlert() { _envAlertPending = false; }

    // LEDs (driven from systemSeverity)
    void updateLeds(uint8_t severity, bool wifiState, bool apMode, bool wifiConnecting);
    void allLedsOff();

private:
    bool _muted = false;
    bool _testing = false;
    uint8_t _beepsRemaining = 0;
    uint8_t _beepsTotal = 0;
    bool _longBeep = false;
    bool _buzzerOn = false;
    uint32_t _beepStart = 0;
    uint32_t _gapStart = 0;
    uint32_t _lastPatternEnd = 0;
    bool _inGap = false;
    uint8_t _quietFrom = 23, _quietTo = 7;
    bool _envAlertPending = false;

    bool _inQuietHours() const;
    void _buzzerSet(bool on);
    void _ledWrite(uint8_t pin, bool on);
    // White LED blink state
    uint8_t _whiteMode = 0;   // 0 off, 1 solid, 2 fast blink, 3 slow blink
    uint32_t _whiteToggle = 0;
    bool _whiteState = false;
};

extern AlertManager alerts;
extern class TimeManager timeManager;
extern class Storage storage;

#endif // ALERTS_H
