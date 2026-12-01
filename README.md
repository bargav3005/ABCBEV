# ABCBEV
An Arduino Nano-based adaptive battery cell balancer using flying-capacitor technology with real-time voltage, temperature, and current monitoring.


# ABCBEV – Adaptive Battery Cell Balancer

## Overview

ABCBEV is an Arduino Nano-based adaptive battery cell balancing system designed to monitor and balance four 12V battery cells connected in series.

The project uses a **flying-capacitor (switched-capacitor) balancing technique** to transfer charge from the highest-voltage cell to the lowest-voltage cell, helping maintain balanced cell voltages.

It also incorporates real-time voltage, temperature, and current monitoring with an OLED display for system status.

## Features

- **Automatic Cell Balancing:** Identifies the highest and lowest voltage cells and balances them automatically.
- **Voltage Monitoring:** Measures individual cell voltages using analog voltage-divider inputs.
- **Temperature Monitoring:** Uses DS18B20 temperature sensors to monitor individual cells.
- **Current Monitoring:** Uses an ACS712 5A current sensor.
- **OLED Display:** Displays cell voltages, temperatures, current, and balancing status.
- **Safety Conditions:** Stops balancing when temperature exceeds 45°C or cell voltage readings fall outside the configured range.
- **Hysteresis Control:** Uses separate start and stop voltage-difference thresholds to prevent unnecessary switching.

## Hardware Components

- Arduino Nano (ATmega328P)
- 4 × 12V battery cells
- Flying capacitor
- PhotoMOS switches
- 4 × DS18B20 temperature sensors
- ACS712 5A current sensor
- 0.96-inch SSD1306 OLED display
- Voltage-divider circuits
- Resistors and connecting wires

## Pin Configuration

| Arduino Pin | Component |
|---|---|
| A0 – A3 | Battery voltage sensing |
| A4 | OLED SDA |
| A5 | OLED SCL |
| A6 | ACS712 current sensor |
| D2 | DS18B20 temperature sensors |
| D3 – D7 | PhotoMOS switch control |

## Working Principle

1. The Arduino continuously reads the voltage of all four battery cells.
2. It calculates the voltage difference between the highest and lowest cells.
3. When the voltage difference exceeds 0.05V, balancing is initiated.
4. The flying capacitor first charges from the highest-voltage cell.
5. After an all-switches-off interval, the capacitor transfers charge to the lowest-voltage cell.
6. This process repeats until the voltage difference falls below 0.02V.
7. Temperature and voltage safety conditions are continuously monitored to control balancing operation.

## Software Requirements

- Arduino IDE or PlatformIO
- PlatformIO AVR platform
- Required libraries:
  - Adafruit SSD1306
  - Adafruit GFX Library
  - OneWire
  - DallasTemperature

## Project Structure

```text
ABCBEV/
├── src/
│   └── main.cpp
├── diagram.json
├── platformio.ini
├── wokwi.toml
└── .gitignore
```

## Simulation

The project includes a Wokwi circuit diagram (`diagram.json`) and PlatformIO configuration for the Arduino Nano.

The simulation circuit provides a representation of the sensing, display, temperature monitoring, and switch-control interfaces.

## Safety Note

This project is a prototype. Actual battery-pack implementation requires properly rated components, isolated switching, appropriate protection circuits, and thorough hardware testing. The configured voltage and temperature thresholds should be validated for the specific battery chemistry and hardware.

## License

This project is intended for educational and research purposes.
