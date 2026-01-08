#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// --- System Info ---
#define HOSTNAME        "svampare"       // http://svampare.local
#define AP_SSID         "Svampare Setup" // Captive Portal Name
#define AP_PASS         "mycelium"       // Captive Portal Password

// --- MQTT Config ---
// Note: HOST/PORT will be configured via Web Portal later, 
// but we set defaults or hardcoded for now if user wants.
#define MQTT_TOPIC_STATUS      "svampare/status"
#define MQTT_TOPIC_SET_MODE    "svampare/set/mode"
#define MQTT_TOPIC_SET_MANUAL  "svampare/set/manual"

#include <Arduino.h>

// --- Pin Definitions (ESP8266 / NodeMCU) ---

// I2C OLED Display
#define PIN_OLED_SCL    5   // D1
#define PIN_OLED_SDA    4   // D2

// Sensors
#define PIN_DHT         2   // D4
#define DHT_TYPE        DHT22

// Actuators
// Note: Relays are often Active LOW, but depends on the module. 
// We'll define macros to easily flip logic if needed.
#define PIN_RELAY_MIST_FAN  14  // D5 (Fan 1)
#define PIN_RELAY_MISTER    12  // D6 (Puck)
#define PIN_RELAY_FRESH_AIR 13  // D7 (Fan 2)

// Logic Levels for Relay (Active LOW modules)
#define RELAY_ON        LOW 
#define RELAY_OFF       HIGH

// --- Serial Debug ---
#define SERIAL_BAUD     115200

#endif
