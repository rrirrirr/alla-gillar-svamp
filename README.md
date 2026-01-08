# MycoClimate Kuggis Edition 🍄

A minimalist automated mushroom growing chamber built into an IKEA Kuggis box.

## 🌟 Features
- **Automated Climate Control**: Regulation of humidity and fresh air exchange.
- **Connectivity**: Wi-Fi enabled with MQTT support for Home Assistant integration.
- **Stealth Design**: All tech hidden in a "Monolith Sidecar" tower.
- **User Interface**: 0.96" OLED display for at-a-glance status.

## 🛠 Hardware List
- **Chassis**: IKEA Kuggis (White)
- **Controller**: NodeMCU v2/v3 (ESP8266)
- **Sensors**: DHT22 (Temp & Humidity)
- **Display**: 0.96" I2C OLED (SSD1306/SH1106)
- **Actuators**:
    - 5V 2-Channel Relay Module
    - 80mm 5V Brushless Fan (Usb Type)
    - Ultrasonic Mist Maker ("Puck")

## ⚡️ Wiring Guide

This guide ensures you can safely test the hardware.

> [!CAUTION]
> **Safety First!** Ensure your 5V power source is disconnected while wiring. Double-check all VCC/GND connections to avoid short circuits.

### 1. Pin Configuration (NodeMCU)

| Component | Pin (NodeMCU) | Description |
| :--- | :--- | :--- |
| **OLED (I2C)** | **D1** (GPIO 5) | SCL (Clock) |
| | **D2** (GPIO 4) | SDA (Data) |
| | 3V3 / GND | Power |
| **DHT22** | **D4** (GPIO 2) | Data Signal |
| | 3V3 / GND | Power |
| **Relay 1 (Fan)** | **D5** (GPIO 14) | Signal (IN1) |
| **Relay 2 (Mist)** | **D6** (GPIO 12) | Signal (IN2) |
| **Relay Power** | VU / Vin (5V) | **Important**: Relays need 5V, not 3.3V |

### 2. Wiring the Relays (The "Switch")

The relay acts as a switch on the **Positive (+)** wire of your devices.

**Fan Connection:**
1. Cut the **RED** wire of your USB Fan cable.
2. Connect the "Power side" Red wire to Relay 1 `COM` (Common).
3. Connect the "Fan side" Red wire to Relay 1 `NO` (Normally Open).
4. Leave the Black/Ground wire connected directly (or bypass relay).

**Mist Puck Connection:**
1. Same principle. Cut the positive wire (or use a breakout USB cable).
2. "Power side" to Relay 2 `COM`.
3. "Device side" to Relay 2 `NO`.

```mermaid
graph TD
    MCU[NodeMCU ESP8266]
    RELAY[2-Channel Relay]
    FAN[5V Fan]
    MIST[Mist Maker]
    OLED[OLED Display]
    DHT[DHT22 Sensor]

    %% I2C
    MCU -- D1/D2 --> OLED
    MCU -- 3V3/GND --> OLED

    %% DHT
    MCU -- D4 --> DHT
    MCU -- 3V3/GND --> DHT

    %% Relay Control Signals
    MCU -- D5 --> RELAY(IN1)
    MCU -- D6 --> RELAY(IN2)
    MCU -- VU/5V --> RELAY(VCC)
    MCU -- GND --> RELAY(GND)

    %% Power Side
    USB[5V Power Source] -- 5V --> RELAY(COM)
    RELAY(NO1) --> FAN -- GND --> USB
    RELAY(NO2) --> MIST -- GND --> USB
```

## 💻 Software Setup

### 1. Prerequisites
- **VS Code** with **PlatformIO** extension installed.

### 2. Quick Start
1. Clone/Open this repository.
2. Connect NodeMCU via USB.
3. Upload the `HardwareTest` firmware (Coming soon) to verify connections.

## 🌐 Home Assistant Configuration
(Coming soon: YAML configuration for MQTT integration)

## 🚀 Future Upgrades
Here are some ideas for "Version 2.0":
- **4-Channel Relay Module**: Cleaner wiring than daisy-chaining two modules.
- **MOSFET Modules**: Instead of Relays for the fans. Allows **PWM speed control** (running fans silently at 30% speed) instead of just On/Off clicks.
- **CO2 Sensor (SCD40)**: For true CO2-based flush cycles.
- **Internal Power Supply (Mean Well LRS-50-24)**: Replace the wall-wart adapter with an internal metal PSU for a cleaner "box-only" build.
- **IEC C14 Socket**: Add a computer-style power socket to the back of the case for a removable cord.
- **DC-DC Buck Converter (LM2596)**: To step down the internal 24V to 5V, eliminating all USB chargers.

