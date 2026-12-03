/**
 * FreshTrack — DHT11 temperature/humidity sensor
 */
#include "sensors.h"
#include "time_manager.h"

Sensors sensors;

static const char* TAG = "SENSORS";

void Sensors::begin() {
    _dht.begin();
    _env.temperature = NAN;
    _env.humidity = NAN;
    _env.valid = false;
    _env.lastOkMillis = 0;
    _env.lastOkUnix = 0;
    _env.connected = false;
    _env.tempWarn = TEMP_WARN_DEFAULT;
    _env.humWarn = HUMIDITY_WARN_DEFAULT;
    _env.tempExceeded = false;
    _env.humExceeded = false;
    Serial.println(F("[SENSORS] DHT11 initialized"));
}

void Sensors::loop() {
    uint32_t now = millis();
    if ((now - _lastRead) >= INTERVAL_DHT_READ_MS) {
        forceRead();
    }
}

void Sensors::forceRead() {
    _lastRead = millis();

    float h = _dht.readHumidity();
    float t = _dht.readTemperature();

    if (isnan(h) || isnan(t)) {
        _failCount++;
        if (_failCount >= 3) {
            _env.valid = false;
            _env.temperature = NAN;
            _env.humidity = NAN;
        }
        return;
    }

    _failCount = 0;
    _env.connected = true;
    _env.valid = true;
    _env.temperature = t;
    _env.humidity = h;
    _env.lastOkMillis = millis();
    _env.lastOkUnix = timeManager.nowUnix();

    // Check thresholds
    _env.tempExceeded = (t > _env.tempWarn);
    _env.humExceeded = (h > _env.humWarn);

    Serial.printf_P(PSTR("[SENSORS] T=%.1f C, H=%.0f%%\n"), t, h);
}
