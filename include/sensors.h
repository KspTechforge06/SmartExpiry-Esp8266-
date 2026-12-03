/**
 * FreshTrack — DHT11 environment sensor
 */
#ifndef SENSORS_H
#define SENSORS_H

#include <Arduino.h>
#include <DHT.h>
#include "config.h"

struct EnvReading {
    float    temperature;   // °C, NAN if invalid
    float    humidity;       // %RH, NAN if invalid
    bool     valid;
    uint32_t lastOkMillis;
    uint32_t lastOkUnix;
    bool     connected;      // at least one successful read since boot
    float    tempWarn;       // thresholds (from settings)
    float    humWarn;
    bool     tempExceeded;
    bool     humExceeded;
};

class Sensors {
public:
    void begin();
    void loop();                    // non-blocking, reads every INTERVAL_DHT_READ_MS
    const EnvReading& get() const { return _env; }
    void setThresholds(float t, float h) { _env.tempWarn = t; _env.humWarn = h; }
    void forceRead();
private:
    DHT _dht{PIN_DHT, DHT_TYPE};
    EnvReading _env;
    uint32_t _lastRead = 0;
    uint8_t _failCount = 0;
};

extern Sensors sensors;

#endif // SENSORS_H
