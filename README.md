# RAFFY 👾

A small ESP32-C3 powered digital pet inspired by the classic Tamagotchi.

## About the Project

Raffy started as a fun personal project during my semester break after completing my first semester at Thapar Institute of Engineering and Technology.

The idea wasn't to solve a major real-world problem. I simply wanted to explore microcontrollers, embedded programming and wireless communication while building something I would enjoy using.

The eventual goal is to fit everything into a small, portable keychain.

## Features

- Expressive 128 × 64 monochrome OLED animations
- 18 animation frames across four emotional states
- Hunger, happiness and energy management
- Feeding, playing and sleeping mechanics
- Persistent storage of pet statistics
- Bluetooth Low Energy (BLE) communication
- Wi-Fi access point hosted by the ESP32
- Interactive companion web app
- Wireless control without an internet connection
- Physical button support in firmware (hardware testing pending)

## Hardware

| Component | Specification |
|---|---|
| Microcontroller | ESP32-C3 Super Mini |
| Display | 0.96-inch SSD1306 OLED |
| Resolution | 128 × 64 pixels |
| Flash memory | 4 MB |
| Communication | Wi-Fi and BLE |
| Physical controls | 3 tactile buttons (planned) |
| Circuit board | Perfboard (planned) |
| Enclosure | Custom 3D-printed shell (planned) |

## Software and Tools

- Arduino IDE
- C/C++
- HTML, CSS and JavaScript
- Python
- U8g2 graphics library
- ESP32 Preferences library
- ESP32 native BLE library
- Git and GitHub

## Animation States

Raffy communicates through expressive pixel animations.

| State | Description |
|---|---|
| Idle | Relaxed eyes with occasional blinking |
| Hungry | Sad eyes indicating low fullness |
| Happy | Jumping animation with hearts |
| Sleeping | Closed eyes |

## System Architecture

The ESP32 acts as the central controller, managing pet statistics,
animations, persistent storage and incoming commands.

```text
          Companion Web App
                  |
                Wi-Fi
                  |
             ESP32-C3
                  |
              Pet Engine
            /     |      \
          OLED   BLE    Storage
                  |
             Phone Control
```

All interfaces communicate with the same pet engine, allowing
Raffy's statistics and behaviour to remain consistent.

## Companion Web App

The website is hosted directly on the ESP32, eliminating the
need for external servers or an internet connection.

To access the interface:

1. Power on the ESP32.
2. Connect to Raffy's Wi-Fi network.
3. Open a browser.
4. Navigate to http://192.168.4.1.

The interface allows users to view pet statistics, feed Raffy,
play with it and control its sleeping state.

## Arduino Configuration

| Setting | Value |
|---|---|
| Board | ESP32C3 Dev Module |
| Flash Size | 4 MB |
| CPU Frequency | 160 MHz |
| USB CDC On Boot | Enabled |
| Baud Rate | 115200 |
| Partition Scheme | Huge APP (3MB No OTA/1MB SPIFFS) |

The larger application partition is required for the current
firmware containing both Bluetooth and Wi-Fi functionality.

## OLED Wiring

| OLED | ESP32-C3 |
|---|---|
| VCC | 3.3V |
| GND | GND |
| SDA | GPIO4 |
| SCL | GPIO5 |

This wiring assumes a compatible 3.3V I2C SSD1306 display.

## Development Challenges

A considerable part of this project involved figuring out
why things weren't working.

Some of the challenges encountered include:

- Serial communication and COM port detection issues.
- Bluetooth library and API compatibility.
- Firmware exceeding 108% of the allocated program storage.
- Understanding and modifying ESP32 flash partitions.
- Wi-Fi access point initialisation failures.
- Missing JavaScript assets in the embedded website.
- Designing expressive animations within a limited OLED resolution.

Working through these problems helped me understand the
relationship between hardware, firmware and software.

## Development Roadmap

### Completed

- [x] ESP32 programming and serial communication
- [x] Pixel animation design
- [x] Pet mechanics
- [x] Persistent storage implementation
- [x] Bluetooth communication
- [x] Companion web app
- [x] ESP32-hosted Wi-Fi server
- [x] Wireless website interaction

### Upcoming

- [ ] Physical OLED integration and testing
- [ ] Tactile button integration
- [ ] Power consumption optimisation
- [ ] Portable power system
- [ ] Compact perfboard assembly
- [ ] Enclosure design
- [ ] Final keychain assembly
- [ ] Battery life and reliability testing

## Project Status

Currently under development.

Raffy is a personal learning project rather than a commercial
product. The software prototype is functional, while physical
integration and miniaturisation are still in progress.

## Acknowledgements

- Inspired by the classic Tamagotchi.
- Built using the Arduino and Espressif ecosystems.
- AI-assisted programming, debugging and interface development.

## Author

Raghav Khandelwal

First Year Electronics, Instrumentation and Control Engineering

Thapar Institute of Engineering and Technology
