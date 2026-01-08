#pragma once
#include <Arduino.h>
#include <vector>
#include <DHT.h>
#include "config.h"

struct MushroomPreset {
    String name;
    float targetHum; // %
    float tempLow;   // C
    float tempHigh;  // C
    int faeFreq;     // Minutes between fresh air exchange
    int faeDuration; // Seconds of fresh air
};

class ClimateController {
public:
    ClimateController();
    void setup();
    void update(); // Call in loop()

    // Control
    void setPreset(String presetName);
    void setManualRelay(int relayPin, bool state);
    std::vector<String> getPresetNames();

    // Getters
    float getTemp() { return _lastTemp; }
    float getHum() { return _lastHum; }
    String getCurrentPresetName() { return _currentPreset.name; }
    float getTargetHum() { return _currentPreset.targetHum; }
    int getFaeFreq() { return _currentPreset.faeFreq; }
    int getFaeDuration() { return _currentPreset.faeDuration; }
    bool getRelayState(int pin);

    // Control
    void updateCurrentPreset(float targetHum, int faeFreq, int faeDuration);

private:
    DHT _dht;
    unsigned long _lastUpdate;
    unsigned long _lastSensorRead;
    
    float _lastTemp;
    float _lastHum;

    // Logic State
    MushroomPreset _currentPreset;
    MushroomPreset _customPreset; // Store user settings here
    bool _manualMode;

    // Helpers
    void applyLogic();
    void runRelays();
};
