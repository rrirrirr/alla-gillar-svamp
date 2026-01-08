#include "Climate.h"

ClimateController::ClimateController() : _dht(PIN_DHT, DHT_TYPE) {
    _lastUpdate = 0;
    _lastSensorRead = 0;
    _manualMode = false;
    
    // Default Preset: Oyster
    _currentPreset = {"Oyster", 90.0, 18.0, 24.0, 15, 60}; // 90% RH, FAE every 15 min for 60s
    _customPreset = _currentPreset; // Init custom with default
    _customPreset.name = "Custom";
}

void ClimateController::setup() {
    // Pins
    pinMode(PIN_RELAY_MIST_FAN, OUTPUT);
    pinMode(PIN_RELAY_MISTER, OUTPUT);
    pinMode(PIN_RELAY_FRESH_AIR, OUTPUT);

    digitalWrite(PIN_RELAY_MIST_FAN, RELAY_OFF);
    digitalWrite(PIN_RELAY_MISTER, RELAY_OFF);
    digitalWrite(PIN_RELAY_FRESH_AIR, RELAY_OFF);

    _dht.begin();
}

void ClimateController::setPreset(String presetName) {
    if (presetName == "Oyster") {
        _currentPreset = {"Oyster", 90.0, 15.0, 25.0, 15, 60};
    } else if (presetName == "Lion's Mane") {
        _currentPreset = {"Lion's Mane", 85.0, 18.0, 24.0, 10, 120}; // More air
    } else if (presetName == "Incubation") {
        _currentPreset = {"Incubation", 0.0, 20.0, 24.0, 0, 0}; // No humidification
    } else if (presetName == "Custom") {
        _currentPreset = _customPreset; // Restore custom settings
    }
    _manualMode = false;
}

void ClimateController::updateCurrentPreset(float targetHum, int faeFreq, int faeDuration) {
    _currentPreset.name = "Custom"; 
    _currentPreset.targetHum = targetHum;
    _currentPreset.faeFreq = faeFreq;
    _currentPreset.faeDuration = faeDuration;
    
    // Save to custom storage
    _customPreset = _currentPreset;
}

std::vector<String> ClimateController::getPresetNames() {
    std::vector<String> names;
    names.push_back("Oyster");
    names.push_back("Lion's Mane");
    names.push_back("Incubation");
    names.push_back("Custom");
    return names;
}

void ClimateController::update() {
    unsigned long now = millis();

    // 1. Read Sensors (Every 2 seconds)
    if (now - _lastSensorRead > 2000) {
        _lastSensorRead = now;
        _lastHum = _dht.readHumidity();
        _lastTemp = _dht.readTemperature();
        
        // Debug
        if (!isnan(_lastHum)) {
            // Serial.printf("T: %.1f H: %.1f\n", _lastTemp, _lastHum);
        }
    }

    // 2. Logic Loop
    applyLogic();
}

void ClimateController::applyLogic() {
    if (_manualMode) return; // Don't override manual settings

    if (isnan(_lastHum)) {
        // Failsafe: Turn off everything if sensor dies
        digitalWrite(PIN_RELAY_MISTER, RELAY_OFF);
        // Maybe keep fresh air on just in case? 
        // For now, safe state = OFF
        return; 
    }

    // --- Humidification Logic (Hysteresis) ---
    // --- Humidification Logic (Hysteresis) ---
    // Target 90%. On at < 89%. Off at > 90%
    float lowerBound = _currentPreset.targetHum - 1.0; 
    
    // Check State based on Mister Relay
    bool isHumidifying = (digitalRead(PIN_RELAY_MISTER) == RELAY_ON);

    if (isHumidifying) {
        // Enforce Fan Sync (If Mister is ON, Fan MUST be ON)
        if (digitalRead(PIN_RELAY_MIST_FAN) != RELAY_ON) {
            digitalWrite(PIN_RELAY_MIST_FAN, RELAY_ON);
        }

        // Stop if we reached target
        if (_lastHum >= _currentPreset.targetHum) {
             digitalWrite(PIN_RELAY_MISTER, RELAY_OFF);
             digitalWrite(PIN_RELAY_MIST_FAN, RELAY_OFF); 
        }
    } else {
        // Start if too low
        if (_lastHum < lowerBound && _currentPreset.targetHum > 10.0) { 
             digitalWrite(PIN_RELAY_MISTER, RELAY_ON);
             digitalWrite(PIN_RELAY_MIST_FAN, RELAY_ON);
        }
    }

    // --- Fresh Air Logic (Timer based) ---
    // TODO: Implement timer logic for FAE based on _currentPreset.faeFreq
    // For now: Just OFF
    digitalWrite(PIN_RELAY_FRESH_AIR, RELAY_OFF); 
}

bool ClimateController::getRelayState(int pin) {
    return (digitalRead(pin) == RELAY_ON);
}
