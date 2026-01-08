#include "Network.h"
#include <LittleFS.h>
#include <functional>

NetworkManager::NetworkManager(ClimateController* climate, DisplayManager* display) 
    : _climate(climate), _display(display), _server(80) {
    _lastMqttReconnectAttempt = 0;
    _lastWifiReconnectAttempt = 0;
}

void NetworkManager::setup() {
    Serial.println("Network: Mounting FS...");
    _display->showStartupText("Mounting FS...");
    
    if (!LittleFS.begin()) {
        Serial.println("Network: LittleFS Mount Failed. Formatting...");
        _display->showStartupText("FS Fail. Formatting...");
        LittleFS.format();
        LittleFS.begin();
    }
    
    _display->showStartupText("Web Server Setup...");
    Serial.println("Network: Web Server Setup...");
    setupWebServer();

    // Check for Config
    bool stationMode = false;
    Serial.println("Network: Checking Config...");
    _display->showStartupText("Checking Config...");
    if (LittleFS.exists("/config.json")) {
        _display->showStartupText("Config Found...");
        File configFile = LittleFS.open("/config.json", "r");
        if (configFile) {
            _display->showStartupText("Reading Config...");
            size_t size = configFile.size();
            if (size > 1024) {
                _display->showStartupText("Config too big!");
                configFile.close(); 
            } else {
                std::unique_ptr<char[]> buf(new char[size]);
                configFile.readBytes(buf.get(), size);
                configFile.close();
                
                _display->showStartupText("Parsing JSON...");
                JsonDocument doc; // ArduinoJson v7
                DeserializationError error = deserializeJson(doc, buf.get());

                if (error) {
                    _display->showStartupText("JSON Error!");
                    delay(1000);
                } else {
                    const char* ssid = doc["ssid"];
                    const char* pass = doc["pass"];
                    
                    if (ssid) {
                        _display->showStartupText("Connecting WiFi...");
                        WiFi.mode(WIFI_STA);
                        WiFi.begin(ssid, pass);
                        stationMode = true;
                    }
                }
            }
        }
    } else {
        _display->showStartupText("No Config File.");
    } 
    
    if (!stationMode) {
        Serial.println("Network: Starting AP...");
        // No config, start AP + DNS
        // IMPORTANT: Disable sleep to make Web Server responsive!
        WiFi.setSleepMode(WIFI_NONE_SLEEP);
        
        WiFi.mode(WIFI_AP);
        WiFi.softAP(AP_SSID, AP_PASS);
        
        Serial.print("AP Started. IP: ");
        Serial.println(WiFi.softAPIP());

        // Start DNS Server (Redirect all to this IP)
        _dnsServer.start(53, "*", WiFi.softAPIP());
    }
    
    Serial.println("Network: MQTT Init...");
    // MQTT Setup
    _mqttClient.onConnect(std::bind(&NetworkManager::onMqttConnect, this, std::placeholders::_1));
    _mqttClient.onDisconnect(std::bind(&NetworkManager::onMqttDisconnect, this, std::placeholders::_1));
    _mqttClient.onMessage(std::bind(&NetworkManager::onMqttMessage, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, std::placeholders::_5, std::placeholders::_6));
    
    _server.begin();
    Serial.println("Network: Web Server Started.");
}

void NetworkManager::setupWebServer() {
    // 1. Root / Dashboard
    _server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
        String html = "<!DOCTYPE html><html><head><title>SVAMPARE</title>";
        html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
        html += "<style>";
        html += "body { font-family: 'Segoe UI', sans-serif; background: #1a1a1a; color: #eee; margin: 0; padding: 20px; }";
        html += ".container { max-width: 400px; margin: 0 auto; }";
        html += ".card { background: #2d2d2d; padding: 20px; border-radius: 12px; margin-bottom: 20px; box-shadow: 0 4px 6px rgba(0,0,0,0.3); }";
        html += "h1 { font-size: 24px; margin-bottom: 20px; color: #4CAF50; text-align: center; letter-spacing: 1px; }";
        html += "h2 { font-size: 18px; border-bottom: 1px solid #444; padding-bottom: 10px; margin-top: 0; color: #ccc; }";
        html += ".stat-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; text-align: center; margin-bottom: 15px; }";
        html += ".stat-box { background: #333; padding: 10px; border-radius: 8px; }";
        html += ".stat-val { font-size: 24px; font-weight: bold; color: #fff; }";
        html += ".stat-lbl { font-size: 12px; color: #aaa; text-transform: uppercase; }";
        html += ".setting-row { margin-bottom: 20px; text-align: left; }";
        html += "label { display: block; font-weight: bold; margin-bottom: 4px; font-size: 14px; color: #fff; }";
        html += ".desc { font-size: 12px; color: #888; margin-bottom: 8px; line-height: 1.4; }";
        html += "input[type=number], select { width: 100%; padding: 12px; border-radius: 6px; border: 1px solid #444; background: #222; color: #fff; box-sizing: border-box; font-size: 16px; }";
        html += "input[type=number]:focus, select:focus { border-color: #4CAF50; outline: none; }";
        html += "button { background: #4CAF50; color: white; border: none; padding: 15px; width: 100%; border-radius: 8px; font-size: 16px; font-weight: bold; cursor: pointer; transition: background 0.2s; margin-top: 10px; }";
        html += "button:hover { background: #45a049; }";
        html += ".loader{border:3px solid #f3f3f3;border-top:3px solid #4CAF50;border-radius:50%;width:20px;height:20px;animation:spin 1s linear infinite;display:inline-block;vertical-align:middle;} @keyframes spin{0%{transform:rotate(0deg);}100%{transform:rotate(360deg);}}";
        html += "</style>";
        html += "<script>";
        html += "function loadData(){";
        html += "  fetch('/api/status').then(r=>r.json()).then(d=>{";
        html += "    document.getElementById('temp').innerHTML = d.temp.toFixed(1) + '&deg;C';";
        html += "    document.getElementById('hum').innerHTML = d.hum.toFixed(1) + '%';";
        html += "    let sel = document.getElementById('presetSel');";
        html += "    if(sel.options.length===0) loadPresets(d.preset);"; 
        html += "    else if(document.activeElement!==sel) sel.value = d.preset;";
        html += "    if(document.activeElement.tagName!=='INPUT') {"; 
        html += "       if(d.targetHum) document.getElementById('tHum').value = d.targetHum;";
        html += "       if(d.faeFreq) document.getElementById('fFreq').value = d.faeFreq;";
        html += "       if(d.faeDur) document.getElementById('fDur').value = d.faeDur;";
        html += "    }";
        html += "  });";
        html += "}";
        html += "function loadPresets(current){";
        html += "  fetch('/api/presets').then(r=>r.json()).then(arr=>{";
        html += "    let s = document.getElementById('presetSel');";
        html += "    arr.forEach(p=>{ let o=document.createElement('option'); o.text=p; o.value=p; s.add(o); });";
        html += "    s.value = current;";
        html += "  });";
        html += "}";
        html += "function setPreset(val){ ";
        html += "  fetch('/api/set-preset?name='+val, {method:'POST'}).then(()=>setTimeout(loadData, 500)); ";
        html += "}";
        html += "function saveSettings(){";
        html += "  let btn = document.getElementById('saveBtn'); btn.innerHTML='<div class=\"loader\"></div> Saving...';";
        html += "  let h = document.getElementById('tHum').value;";
        html += "  let f = document.getElementById('fFreq').value;";
        html += "  let d = document.getElementById('fDur').value;";
        html += "  fetch('/api/set-settings?hum='+h+'&freq='+f+'&dur='+d, {method:'POST'}).then(r=>{ setTimeout(()=>{ btn.innerText='SETTINGS SAVED'; setTimeout(()=>{btn.innerText='UPDATE SETTINGS';}, 2000); }, 500); });";
        html += "}";
        html += "window.onload=loadData; setInterval(loadData, 2000);";
        html += "</script>";
        html += "</head><body>";
        html += "<div class='container'>";
        html += "<h1>SVAMPARE OS</h1>";
        
        // Settings Link in AP mode
        if (WiFi.getMode() == WIFI_AP) {
            html += "<div class='card' style='text-align:center;'><a href='/settings' style='color:#4CAF50;text-decoration:none;font-weight:bold;'>⚠️ CONFIGURE WI-FI</a></div>";
        }

        // Status Card
        html += "<div class='card'><h2>Current Status</h2>";
        html += "<div class='stat-grid'>";
        html += "<div class='stat-box'><div class='stat-val' id='temp'>--</div><div class='stat-lbl'>Temp</div></div>";
        html += "<div class='stat-box'><div class='stat-val' id='hum'>--</div><div class='stat-lbl'>Humidity</div></div>";
        html += "</div>";
        html += "<div class='setting-row'><label>Active Program</label>";
        html += "<div class='desc'>Select a preset profile for your mushrooms.</div>";
        html += "<select id='presetSel' onchange='setPreset(this.value)'></select></div>";
        html += "</div>";

        // Settings Card
        html += "<div class='card'><h2>Fine Tuning</h2>";
        
        html += "<div class='setting-row'><label>Target Humidity (%)</label>";
        html += "<div class='desc'>The system will mist to maintain this humidity level.</div>";
        html += "<input type='number' id='tHum' step='0.1'></div>";

        html += "<div class='setting-row'><label>Fresh Air Frequency (min)</label>";
        html += "<div class='desc'>How often to run the fan to flush out CO2 (Fresh Air Exchange).</div>";
        html += "<input type='number' id='fFreq'></div>";

        html += "<div class='setting-row'><label>Fresh Air Duration (sec)</label>";
        html += "<div class='desc'>How long the fan runs during each exchange cycle.</div>";
        html += "<input type='number' id='fDur'></div>";

        html += "<button id='saveBtn' onclick='saveSettings()'>UPDATE SETTINGS</button>";
        html += "</div>";

        html += "</div></body></html>";
        request->send(200, "text/html", html);
    });

    // 2. Settings / Wi-Fi Form
    _server.on("/settings", HTTP_GET, [](AsyncWebServerRequest *request){
         String html = "<html><head><meta name='viewport' content='width=device-width, initial-scale=1'>";
         html += "<style>body{font-family:sans-serif;background:#222;color:#fff;padding:20px;} select,input{padding:10px;width:100%;margin-bottom:10px;} button{background:#0f0;border:none;padding:15px;width:100%;font-weight:bold;cursor:pointer;} .loader{border:4px solid #f3f3f3;border-top:4px solid #3498db;border-radius:50%;width:30px;height:30px;animation:spin 2s linear infinite;} @keyframes spin{0%{transform:rotate(0deg);}100%{transform:rotate(360deg);}}</style>";
         html += "<script>";
         html += "function startScan(){ fetch('/api/scan').then(r=>pollScan()); }";
         html += "function pollScan(){ setTimeout(()=>{ fetch('/api/scan-results').then(r=>r.json()).then(data=>{ ";
         html += "  if(data.running){ pollScan(); } else { ";
         html += "    let s = document.getElementById('ssid'); s.innerHTML=''; ";
         html += "    data.networks.forEach(n=>{ let o=document.createElement('option'); o.text=n.ssid+' ('+n.rssi+')'; o.value=n.ssid; s.add(o); }); ";
         html += "    document.getElementById('loading').style.display='none'; document.getElementById('form').style.display='block'; ";
         html += "  } }); }, 1000); }";
         html += "window.onload=startScan;";
         html += "</script></head><body><h1>Wi-Fi Setup</h1>";
         html += "<div id='loading'><div class='loader'></div> Scanning...</div>";
         html += "<div id='form' style='display:none'><form action='/save' method='POST'>Select Network:<br>";
         html += "<select id='ssid' name='ssid'></select><br>";
         html += "Password (visible):<br><input type='text' name='pass'><br><br>";
         html += "<input type='submit' value='Save & Reboot'></form></div>";
         html += "</body></html>";
         request->send(200, "text/html", html);
    });

    // API: Start Scan
    _server.on("/api/scan", HTTP_GET, [](AsyncWebServerRequest *request){
        WiFi.scanNetworks(true); // Async scan
        request->send(200, "text/plain", "Started");
    });

    // API: Scan Results
    _server.on("/api/scan-results", HTTP_GET, [](AsyncWebServerRequest *request){
        int n = WiFi.scanComplete();
        JsonDocument doc;
        if (n == -2) {
            doc["running"] = true;
        } else if (n == -1) {
             doc["running"] = true; // Still running?
        } else {
            doc["running"] = false;
            JsonArray networks = doc["networks"].to<JsonArray>();
            for (int i = 0; i < n; ++i) {
                JsonObject net = networks.add<JsonObject>();
                net["ssid"] = WiFi.SSID(i);
                net["rssi"] = WiFi.RSSI(i);
            }
            WiFi.scanDelete();
        }
        String response;
        serializeJson(doc, response);
        request->send(200, "application/json", response);
    });

    // API: Set Preset
    _server.on("/api/set-preset", HTTP_POST, [this](AsyncWebServerRequest *request){
        if (request->hasArg("name")) {
            String name = request->arg("name");
            _climate->setPreset(name);
            request->send(200, "text/plain", "OK");
        } else {
            request->send(400, "text/plain", "Missing name");
        }
    });
    
    // API: Set Settings
    _server.on("/api/set-settings", HTTP_POST, [this](AsyncWebServerRequest *request){
        if (request->hasArg("hum") && request->hasArg("freq") && request->hasArg("dur")) {
            float h = request->arg("hum").toFloat();
            int f = request->arg("freq").toInt();
            int d = request->arg("dur").toInt();
            _climate->updateCurrentPreset(h, f, d);
            request->send(200, "text/plain", "OK");
        } else {
            request->send(400, "text/plain", "Missing args");
        }
    });

    // API: Get Presets
    _server.on("/api/presets", HTTP_GET, [this](AsyncWebServerRequest *request){
        JsonDocument doc;
        JsonArray arr = doc.to<JsonArray>();
        std::vector<String> presets = _climate->getPresetNames();
        for(const auto& name : presets) {
            arr.add(name);
        }
        String response;
        serializeJson(doc, response);
        request->send(200, "application/json", response);
    });

    // 3. Save Config
    _server.on("/save", HTTP_POST, [](AsyncWebServerRequest *request){
        String ssid = request->arg("ssid");
        String pass = request->arg("pass");
        
        JsonDocument doc;
        doc["ssid"] = ssid;
        doc["pass"] = pass;
        
        File configFile = LittleFS.open("/config.json", "w");
        serializeJson(doc, configFile);
        configFile.close();
        
        request->send(200, "text/plain", "Saved! Rebooting...");
        delay(1000);
        ESP.restart();
    });

    // 4. API Status (JSON)
    _server.on("/api/status", HTTP_GET, [this](AsyncWebServerRequest *request){
        JsonDocument doc;
        doc["temp"] = _climate->getTemp();
        doc["hum"] = _climate->getHum();
        doc["preset"] = _climate->getCurrentPresetName();
        doc["targetHum"] = _climate->getTargetHum();
        doc["faeFreq"] = _climate->getFaeFreq();
        doc["faeDur"] = _climate->getFaeDuration();
        doc["mist"] = _climate->getRelayState(PIN_RELAY_MISTER);
        
        String response;
        serializeJson(doc, response);
        request->send(200, "application/json", response);
    });
}

void NetworkManager::update() {
    // Process DNS Requests (for Captive Portal)
    if (WiFi.getMode() == WIFI_AP) {
        _dnsServer.processNextRequest();
    }

    // Wi-Fi Reconnect (Hostile network resilience)
    if (WiFi.getMode() == WIFI_STA && WiFi.status() != WL_CONNECTED) {
        if (millis() - _lastWifiReconnectAttempt > 10000) {
            _lastWifiReconnectAttempt = millis();
            Serial.println("Reconnecting to WiFi...");
            WiFi.reconnect();
        }
    }
    
    // MQTT Reconnect (Only if Wi-Fi is good)
    if (WiFi.status() == WL_CONNECTED && !_mqttClient.connected()) {
        if (millis() - _lastMqttReconnectAttempt > 5000) {
            _lastMqttReconnectAttempt = millis();
            // _mqttClient.connect(); // Uncomment when Server is set
        }
    }
}

void NetworkManager::onMqttConnect(bool sessionPresent) {
    Serial.println("Connected to MQTT.");
    _mqttClient.subscribe(MQTT_TOPIC_SET_MODE, 0);
}

void NetworkManager::onMqttDisconnect(AsyncMqttClientDisconnectReason reason) {
    Serial.println("Disconnected from MQTT.");
}

void NetworkManager::onMqttMessage(char* topic, char* payload, AsyncMqttClientMessageProperties properties, size_t len, size_t index, size_t total) {
    String p = String(payload).substring(0, len);
    if (String(topic) == MQTT_TOPIC_SET_MODE) {
        _climate->setPreset(p);
    }
}

// Helpers needed for compilation, currently unused or handled inline
void NetworkManager::connectToWifi() {} 
void NetworkManager::connectToMqtt() {}
void NetworkManager::publishStatus() {}

bool NetworkManager::isWifiConnected() { return WiFi.status() == WL_CONNECTED; }
bool NetworkManager::isMqttConnected() { return _mqttClient.connected(); }
bool NetworkManager::isApMode() { return WiFi.getMode() == WIFI_AP; }
String NetworkManager::getIP() { 
    return (WiFi.getMode() == WIFI_AP) ? WiFi.softAPIP().toString() : WiFi.localIP().toString(); 
}
