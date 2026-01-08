#pragma once
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <DNSServer.h>
#include "ESPAsyncWebServer.h"
#include <AsyncMqttClient.h>
#include <ArduinoJson.h>
#include "Climate.h" // Access to control climate
#include "Display.h" // Include Display definition

class NetworkManager {
public:
    NetworkManager(ClimateController* climate, DisplayManager* display);
    void setup();
    void update(); // Main loop handler

    bool isWifiConnected();
    bool isMqttConnected();
    bool isApMode();
    String getIP();

private:
    ClimateController* _climate;
    DisplayManager* _display;
    AsyncMqttClient _mqttClient;
    AsyncWebServer _server;
    DNSServer _dnsServer;
    
    unsigned long _lastMqttReconnectAttempt;
    unsigned long _lastWifiReconnectAttempt;

    // MQTT Handlers
    void onMqttConnect(bool sessionPresent);
    void onMqttDisconnect(AsyncMqttClientDisconnectReason reason);
    void onMqttMessage(char* topic, char* payload, AsyncMqttClientMessageProperties properties, size_t len, size_t index, size_t total);
    
    void connectToWifi();
    void connectToMqtt();
    void setupWebServer();
    void publishStatus();
};
