#include <Arduino.h>
#include <Wire.h>
#include "config.h"
#include "Climate.h"
#include "Network.h"
#include "Display.h"

// --- Global Modules ---
ClimateController climate;
DisplayManager display;
NetworkManager network(&climate, &display);

void setup() {
    Serial.begin(SERIAL_BAUD);
    Serial.println("\n\n--- SVAMPARE OS v1.0 Booting ---");

    Serial.println("Init Climate...");
    climate.setup();
    Serial.println("Init Display...");
    display.setup();
    Serial.println("Init Network...");
    network.setup();
    
    Serial.println("Boot Complete.");
}

void loop() {
    // Core Logic
    climate.update();
    network.update();

    // Determine status text
    String statusText;
    if (network.isApMode()) {
        statusText = "AP: " + network.getIP();
    } else if (!network.isWifiConnected()) {
        statusText = "WIFI LOST...";
    } else {
        statusText = climate.getCurrentPresetName();
    }

    // Blink a dot to show loop is alive
    if ((millis() / 1000) % 2 == 0) {
        statusText += "."; 
    }

    // UI Update (Throttled to 1s)
    static unsigned long lastDisplayUpdate = 0;
    // Force first update immediately
    if (lastDisplayUpdate == 0 || millis() - lastDisplayUpdate > 1000) {
        lastDisplayUpdate = millis();
        display.update(
            climate.getTemp(),
            climate.getHum(),
            statusText,
            climate.getRelayState(PIN_RELAY_MISTER),
            climate.getRelayState(PIN_RELAY_MIST_FAN),
            climate.getRelayState(PIN_RELAY_FRESH_AIR),
            network.getIP()
        );
    }
    
    // Yield to Wi-Fi stack
    delay(10); 
}
