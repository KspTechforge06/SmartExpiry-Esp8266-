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
    
    // Button setup
    pinMode(PIN_BUTTON, INPUT_PULLUP);
    _buttonState = HIGH;
    _buttonPressed = false;
    _lastButtonMillis = 0;
    _selectedItemId[0] = '\0';
    
    Serial.println(F("[SENSORS] DHT11 + Button initialized"));
}

void Sensors::loop() {
    uint32_t now = millis();
    if ((now - _lastRead) >= INTERVAL_DHT_READ_MS) {
        forceRead();
    }
    
    // Update button state
    _updateButton();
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

void Sensors::_updateButton() {
    uint32_t now = millis();
    uint8_t reading = digitalRead(PIN_BUTTON);
    
    // Debounce: if pin reading changed, start debounce timer
    if (reading != _lastButtonReading) {
        _lastButtonMillis = now;
    }
    
    // If stable for 20ms, update button state
    if ((now - _lastButtonMillis) >= 20) {
        if (reading != _buttonState) {
            _buttonState = reading;
            
            // Button pressed (active LOW)
            if (BUTTON_ACTIVE_LOW && _buttonState == LOW) {
                _buttonPressed = true;
                Serial.println(F("[SENSORS] Button pressed"));
            }
            // Button released
            else if (BUTTON_ACTIVE_LOW && _buttonState == HIGH) {
                _buttonPressed = false;
                Serial.println(F("[SENSORS] Button released"));
            }
        }
    }
    
    _lastButtonReading = reading;
}

bool Sensors::isButtonPressed() {
    return _buttonPressed;
}

const char* Sensors::getSelectedItemId() const {
    return _selectedItemId;
}

void Sensors::setSelectedItemId(const char* id) {
    if (id) {
        strlcpy(_selectedItemId, id, sizeof(_selectedItemId));
    } else {
        _selectedItemId[0] = '\0';
    }
}
