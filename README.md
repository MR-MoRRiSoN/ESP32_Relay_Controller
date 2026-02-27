# ESP32-GSM-Relay-Controller

> SMS & call-controlled relay switch with access management — built on ESP32 + SIM800L.

[![Arduino](https://img.shields.io/badge/Arduino-ESP32-00979D?style=for-the-badge&logo=arduino)](https://www.arduino.cc)
[![Platform](https://img.shields.io/badge/Platform-ESP32-E7352C?style=for-the-badge)](https://espressif.com)
[![GSM](https://img.shields.io/badge/GSM-SIM800L-blue?style=for-the-badge)]()

---

## 📋 About

Control any relay (door, gate, lights, power) remotely via **SMS or phone call** — no internet required, GSM only. Built with FreeRTOS multi-core tasking, SD card persistence, and role-based access control.

---

## ✨ Features

- 📱 **SMS control** — send `on` / `off` to toggle relay
- 📞 **Call control** — call to toggle relay, auto hang-up
- 👥 **Role-based access** — `standard` (on/off only) and `premium` (full control)
- 💾 **SD card persistence** — access list, relay state and balance saved across reboots
- 📊 **Health report via SMS** — signal, status, user count, balance
- 💰 **Balance checking** — USSD query via SMS command
- 🔘 **Physical button** — short press = toggle, long press = signal display
- 💡 **LED indicators** — SD status, signal, relay state, reconnecting
- 🔄 **Auto-reconnect** — automatic SIM recovery on connection loss
- ⚡ **FreeRTOS** — button runs on Core 0, always responsive

---

## 🛠 Hardware

| Component | Details |
|---|---|
| **Microcontroller** | ESP32 |
| **GSM Module** | SIM800L |
| **Storage** | MicroSD card |
| **Output** | Relay module |
| **Indicators** | 3x LED (Red, Yellow, Green) |
| **Input** | Push button |

### Wiring

| Pin | GPIO |
|---|---|
| SD MISO | 19 |
| SD MOSI | 23 |
| SD SCK | 18 |
| SD CS | 5 |
| Relay | 22 |
| SIM RX | 4 |
| SIM TX | 16 |
| LED Red | 33 |
| LED Yellow | 25 |
| LED Green | 26 |
| Button | 32 |

---

## 💡 LED Indicators

| LED | Meaning |
|---|---|
| 🔴 Red | SD card error |
| 🟡 Yellow blinking | Reconnecting to GSM |
| 🟢 Green | Relay is ON |
| 🔴🟡 Both blinking | No GSM signal |
| 🔴🟡🟢 All fast blink | SMS command received |
| Signal display (3s) | 1/2/3 bars = red / +yellow / +green |

---

## 📲 SMS Commands

### Standard users
| Command | Action |
|---|---|
| `on` | Turn relay ON |
| `off` | Turn relay OFF |

### Premium users
| Command | Action |
|---|---|
| `on` / `off` | Toggle relay |
| `status` | Get relay status via SMS reply |
| `health` | Full system report via SMS |
| `balance *111*1#` | Set USSD balance code |
| `access +995XXXXXXXXX` | Add standard user |
| `remove +995XXXXXXXXX` | Remove user |

---

## 🖥️ Serial Commands

```
on / off / toggle       Relay control
status                  System status
health                  Full health report
signal                  Signal quality display
reconnect               Force SIM reconnect
testleds                Test all LEDs
setbalance *111*1#      Set balance USSD code
checkbalance            Query balance
balanceinfo             Show saved balance
adduser +995XXX standard/premium
removeuser +995XXX
listusers
help
```

---

## 🚀 Getting Started

### Requirements

- Arduino IDE 2.x
- ESP32 board package installed
- Libraries: `SD`, `SPI`, `HardwareSerial` (all built-in)

### Install

1. Clone or download this repository
2. Open `ESP32-GSM-Relay-Controller.ino` in Arduino IDE
3. Select board: **ESP32 Dev Module**
4. Upload

### First Boot

1. Insert formatted MicroSD card
2. Power on — yellow LED blinks during init
3. SIM initializes in background (green LED = ready)
4. Send SMS `on` from an authorized number

### Adding First User (Serial)

```
adduser +995XXXXXXXXX premium
```

---

## 📁 Project Structure

```
ESP32-GSM-Relay-Controller/
├── ESP32-GSM-Relay-Controller.ino  # setup() and loop()
├── config.h                    # All pin definitions and constants
├── SimManager.h/.cpp           # SIM800L, SMS, calls, reconnect
├── AccessControl.h/.cpp        # User management (SD-backed)
├── RelayManager.h/.cpp         # Relay toggle and state persistence
├── LedManager.h/.cpp           # LED control and animations
├── SignalManager.h/.cpp        # GSM signal quality
├── BalanceChecker.h/.cpp       # USSD balance queries
└── SerialCommands.h/.cpp       # Serial monitor interface
```

---

## 📄 License

Open source — feel free to use and modify.
