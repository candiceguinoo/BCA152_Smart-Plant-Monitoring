 <div align="center">

# 🌱 Smart Plant Monitoring System

**An ESP32-based plant monitoring project built with ESP-IDF and FreeRTOS**

Monitor soil moisture, temperature, and humidity — then receive plant-condition updates through Gmail, WhatsApp, and Telegram.

![ESP32](https://img.shields.io/badge/Board-ESP32--WROOM--32-E7352C?logo=espressif&logoColor=white)
![ESP-IDF](https://img.shields.io/badge/Framework-ESP--IDF_6.0.1-blue)
![FreeRTOS](https://img.shields.io/badge/RTOS-FreeRTOS-6DB33F)
![Unit Tests](https://img.shields.io/badge/Unit_Tests-75_Passed-success)
![Notifications](https://img.shields.io/badge/Notifications-3_Channels-orange)

</div>

---

| **Course** | BCA152 – Microcontrollers |
|---|---|
| **Board** | ESP32 DevKit V1 (ESP-WROOM-32) |
| **Framework** | ESP-IDF 6.0.1 |
| **RTOS** | FreeRTOS |
| **Language** | C |

> **Project note:** A potentiometer is currently used to simulate soil moisture, and a DHT11 is used in place of the originally intended DHT22.

---
## 🌿 Project Overview

The Smart Plant Monitoring System is an embedded application designed to monitor plant conditions using sensors connected to an ESP32 microcontroller.

It reads soil moisture, temperature, and humidity, processes the sensor readings, and determines whether the soil condition is **DRY**, **NORMAL**, or **WET**.

When a confirmed status change occurs, the system generates a notification and sends it through three communication channels: Gmail, WhatsApp, and Telegram.

The application uses FreeRTOS tasks, queues, and a mutex-protected shared status store to organize sensor acquisition, monitoring, and notification delivery.

---
## 🌼 At a Glance

| 🌡️ Sensors | 🧠 Processing | 📬 Alerts |
|---|---|---|
| Soil moisture, temperature, humidity | FreeRTOS tasks, queues, state classification | Gmail, WhatsApp, Telegram |

---
## ✨ Features

- Soil moisture monitoring using an analog input.
- Temperature and humidity monitoring using a DHT11 sensor.
- Soil condition classification into DRY, NORMAL, and WET.
- Moisture calibration based on measured dry and wet reference values.
- Hysteresis and consecutive-reading confirmation to prevent unstable status changes.
- Notification cool-down to prevent repeated alerts.
- Gmail notification through SMTP.
- WhatsApp notification through WhatsApp Cloud API.
- Telegram notification through Telegram Bot API.
- Wi-Fi connection management and reconnection handling.
- Timestamp generation using SNTP synchronization.
- Sensor reading validation and stale-data detection.
- Host-native unit testing using PlatformIO and Unity.

---
## 🎯 Learning Objectives

This project demonstrates the application of the following concepts:

- Microcontroller programming using the ESP32.
- Embedded C programming with ESP-IDF.
- Real-time task management using FreeRTOS.
- Inter-task communication using queues.
- Shared-data protection using mutexes.
- Analog sensor reading and calibration.
- Digital sensor communication.
- State machines and notification policies.
- Wi-Fi connectivity and HTTP/SMTP communication.
- Error handling, retry mechanisms, and system recovery.
- Unit testing and static code analysis.

---

## 🏗️ System Architecture

The system uses a modular architecture for sensor acquisition, monitoring, network management, and notification delivery.

The ESP32 collects temperature, humidity, and simulated soil moisture readings using the DHT11 sensor and potentiometer. FreeRTOS tasks handle sensor acquisition, monitoring, and notification processing through queues. The system evaluates the readings, determines the soil condition, and sends notifications through Gmail, WhatsApp, and Telegram using Wi-Fi connectivity.

### System Architecture Diagram

```mermaid
flowchart LR
    subgraph INPUT["Sensor Inputs"]
        DHT["DHT11<br/>Temperature and Humidity<br/>Digital, GPIO13"]
        POT["Potentiometer<br/>Simulated Soil Moisture<br/>Analog, GPIO34 (ADC1)"]
    end

    subgraph ESP32["ESP32 DevKit V1 (ESP-WROOM-32)"]
        direction TB

        subgraph ACQUISITION["Sensor Acquisition"]
            DRIVERS["Sensor Drivers<br/>DHT11 and ADC1"]
            SENSOR["sensor_task<br/>Priority 5"]
        end

        SQ[("sensor_queue")]

        subgraph MONITORING["Monitoring and Processing"]
            MONITOR["monitor_task<br/>Priority 4"]
            STATUS["status_store<br/>Mutex Protected"]
        end

        NQ[("notify_queue")]

        NOTIFY["notify_task<br/>Priority 3"]

        WIFI["Wi-Fi Manager<br/>Connection and Reconnection<br/>SNTP Time Synchronization"]

        DRIVERS --> SENSOR
        SENSOR --> SQ
        SQ --> MONITOR
        MONITOR <--> STATUS
        MONITOR --> NQ
        NQ --> NOTIFY
    end

    subgraph SERVICES["Notification Services"]
        GMAIL["Gmail<br/>SMTP over TLS"]
        WHATSAPP["WhatsApp<br/>Cloud API"]
        TELEGRAM["Telegram<br/>Bot API"]
    end

    DHT --> DRIVERS
    POT --> DRIVERS

    WIFI -. Network Connectivity .-> NOTIFY

    NOTIFY --> GMAIL
    NOTIFY --> WHATSAPP
    NOTIFY --> TELEGRAM
```

```mermaid
flowchart LR
    subgraph INPUT["Sensor Inputs"]
        DHT["DHT11<br/>Temperature and Humidity"]
        POT["Potentiometer<br/>Simulated Soil Moisture"]
    end

    subgraph DEVICE["ESP32 DevKit V1"]
        direction TB

        DRIVERS["Sensor Drivers<br/>DHT11 and ADC1"]

        subgraph PROCESSING["Processing and Control"]
            direction TB
            SENSOR["Sensor Task"]
            MONITOR["Monitor Task"]
            STATUS["Soil Status<br/>DRY / NORMAL / WET"]
            NOTIFY["Notification Task"]
        end

        WIFI["Wi-Fi Manager<br/>Connection and SNTP"]
        
        DRIVERS --> SENSOR
        SENSOR --> MONITOR
        MONITOR --> STATUS
        STATUS --> NOTIFY
        WIFI -.-> NOTIFY
    end

    subgraph NETWORK["Communication"]
        ROUTER["Wi-Fi Router<br/>Internet"]
        GMAIL["Gmail<br/>SMTP"]
        WA["WhatsApp<br/>Cloud API"]
        TELEGRAM["Telegram<br/>Bot API"]
    end

    DHT --> DRIVERS
    POT --> DRIVERS

    NOTIFY --> ROUTER
    ROUTER --> GMAIL
    ROUTER --> WA
    ROUTER --> TELEGRAM
```

---

## ⚙️ FreeRTOS Architecture

The application uses three main FreeRTOS tasks to manage sensor acquisition, monitoring, and notification delivery.

| Task | Priority | Stack Size | Responsibility |
|---|---:|---:|---|
| `sensor_task` | 5 | 4096 bytes | Acquires sensor readings and sends samples to the sensor queue |
| `monitor_task` | 4 | 4096 bytes | Validates readings, classifies soil conditions, updates status, and generates events |
| `notify_task` | 3 | 8192 bytes | Formats messages and handles notification delivery |

> [!NOTE]
> **Task Priority**
>
> Higher priority values represent higher task priority. The `sensor_task` has the highest priority, followed by `monitor_task` and `notify_task`.

> [!NOTE]
> **Wi-Fi Manager**
>
> The Wi-Fi manager operates separately in the background and handles connection events, reconnection, and time synchronization.

### Task Communication

FreeRTOS queues handle data transfer between tasks, while a mutex protects shared status data from simultaneous access.

- `sensor_queue` – Transfers sensor readings from `sensor_task` to `monitor_task`.
- `notify_queue` – Transfers notification events from `monitor_task` to `notify_task`.
- `status_mutex` – Protects shared plant status data.

--- 
### 📸 Actual Hardware Setup

<p align="center">
  <img
    src="https://github.com/user-attachments/assets/06a4b7e5-80d6-40a8-b290-49034c6e74b3"
    alt="Actual hardware setup of the Smart Plant Monitoring System using an ESP32, DHT11, and potentiometer"
    width="750"
  />
</p>

<p align="center">
  <em>Physical hardware setup used for testing the Smart Plant Monitoring System.</em>
</p>

## 🔌 Hardware / Simulated Components

| Component | Purpose | Implementation |
|---|---|---|
| ESP32 DevKit V1 | Main microcontroller | ESP-WROOM-32 |
| DHT11 | Temperature and humidity monitoring | Physical sensor |
| Potentiometer | Soil moisture input simulation | Analog input used as a substitute for a capacitive soil moisture sensor |
| USB connection | Power and serial monitoring | ESP32 development board |

> [!NOTE]
> Some hardware components were substituted during testing. The substitutions and their reasons are documented in [`docs/hardware-substitutions.md`](docs/hardware-substitutions.md).

---
## 📍 Pin Configuration

| Component | ESP32 Pin | Description |
|---|---|---|
| DHT11 DATA | GPIO 13 | Digital temperature and humidity data |
| Potentiometer Wiper | GPIO 34 | Analog soil moisture input (ADC1_CH6) |
| DHT11 VCC | 3.3 V | Power supply |
| DHT11 GND | GND | Ground |
| Potentiometer VCC | 3.3 V | Power supply |
| Potentiometer GND | GND | Ground |

The potentiometer uses ADC1 with 12-bit resolution and 12 dB attenuation. The ADC readings are averaged using 16 samples.

> [!NOTE]
> **Troubleshooting History**
>
> Hardware troubleshooting records and solutions are documented in [`docs/results/hardware-troubleshooting.md`](docs/results/hardware-troubleshooting.md).

---
## ⚙️ Task Design

The application uses three FreeRTOS tasks to handle sensor acquisition, monitoring, and notification delivery.

| Task | Priority | Stack Size | Trigger | Responsibility |
|---|---:|---:|---|---|
| `sensor_task` | 5 | 4096 bytes | Every 5 seconds | Reads ADC and DHT11, averages 16 ADC samples, and sends sensor data to `sensor_queue` |
| `monitor_task` | 4 | 4096 bytes | Queue receive | Validates readings, calculates moisture, classifies soil conditions, and generates events |
| `notify_task` | 3 | 8192 bytes | Queue receive | Formats messages, waits for network readiness, and delivers notifications with bounded retries |
| Wi-Fi Manager | Event handler | — | Wi-Fi and IP events | Handles connection, reconnection, SNTP, and network event bits |

> [!NOTE]
> **Task Priority**
>
> Higher priority values represent higher task priority. The `sensor_task` has the highest priority, followed by `monitor_task` and `notify_task`.

> [!NOTE]
> **Stack Monitoring**
>
> Measured remaining stack space during testing:
> - `sensor_task`: approximately 3.1 KB
> - `monitor_task`: approximately 2.8 KB
>
> The `notify_task` uses a larger stack because TLS communication runs inside it.
>
> Test results: [`docs/results/t2-dry-wet.txt`](docs/results/t2-dry-wet.txt)

## 🔄 Inter-Task Communication

FreeRTOS queues, a mutex, and an event group allow tasks to exchange data safely and coordinate network operations.

| Mechanism | Used By | Purpose |
|---|---|---|
| `sensor_queue` (8 items) | `sensor_task` → `monitor_task` | Transfers sensor samples |
| `notify_queue` (8 items) | `monitor_task` → `notify_task` | Transfers notification events |
| `status_store` mutex | `monitor_task` and `notify_task` | Protects shared plant status |
| Event group | Wi-Fi Manager → `notify_task` | Signals network connection and time synchronization |
| `esp_timer` | Wi-Fi Manager | Handles reconnection backoff |

> [!IMPORTANT]
> **Safe Data Transfer**
>
> Queue messages are passed by value, so tasks do not share the same data buffer. The event group allows `notify_task` to wait for Wi-Fi and time synchronization before sending notifications.

## 🌱 Soil Condition State Machine

The system classifies soil moisture into three states: `DRY`, `NORMAL`, and `WET`. After boot, the state begins as `UNKNOWN` until valid readings confirm the initial condition.

### Moisture Classification

| State | Moisture Index | Approx. Raw ADC |
|---|---|---|
| `DRY` | Below 30% | Above 2451 |
| `NORMAL` | 30%–70% | 1661–2451 |
| `WET` | Above 70% | Below 1661 |

### State Confirmation

A soil condition must be confirmed by **three consecutive valid readings** before the system changes its state.

| Transition | Confirmation Threshold |
|---|---|
| `NORMAL` → `DRY` | Below 30% |
| `DRY` → `NORMAL` | At least 35% |
| `NORMAL` → `WET` | Above 70% |
| `WET` → `NORMAL` | At most 65% |

> [!NOTE]
> **Hysteresis and Invalid Readings**
>
> The 5% hysteresis prevents frequent state changes near the thresholds. Invalid readings reset the confirmation streak but do not change the current confirmed state.

### State Flow

```mermaid
flowchart TD
    A["UNKNOWN"] -->|"3 valid readings"| B["DRY / NORMAL / WET"]

    B --> C["NORMAL → DRY"]
    B --> D["NORMAL → WET"]
    B --> E["DRY → NORMAL"]
    B --> F["WET → NORMAL"]

    C --> G["ALERT"]
    D --> G
    E --> H["RECOVERY"]
    F --> H
```

## 🔔 Notification Policy

The system generates notifications based on the confirmed soil condition.

| Notification | Trigger | Cool-down |
|---|---|---|
| `STATUS REPORT` | First confirmed state after boot | None |
| `ALERT` | Confirmed change to `DRY` or `WET` | 15 minutes per state |
| `RECOVERY` | Confirmed return to `NORMAL` | 15 minutes, shared by both recovery events |
| `DEMO TEST` | Demonstration trigger | Bypasses cool-down |

> [!NOTE]
> **Notification Contents**
>
> Each message includes the plant ID, soil condition, moisture percentage, temperature, humidity, timestamp, and notification reason.

### Related Documentation

> For more details, see:
> - [`docs/architecture/states-and-policy.md`](docs/architecture/states-and-policy.md)
> - [`docs/calibration.md`](docs/calibration.md)

---
## 📁 Repository Structure

The project is organized into modular components, application tasks, documentation, and unit tests.

```text
BCA152_Smart-Plant-Monitoring/
├── components/                 Modular system components
│   ├── connectivity/          Wi-Fi and network services
│   │   ├── include/
│   │   └── src/
│   ├── monitoring/             Soil monitoring and classification
│   │   ├── include/
│   │   └── src/
│   └── sensors/                Sensor drivers and acquisition
│       ├── include/
│       └── src/
├── docs/                       Project documentation and results
│   ├── architecture/            Architecture and system policies
│   ├── results/                 Test and troubleshooting records
│   ├── calibration.md           Soil moisture calibration
│   ├── hardware-substitutions.md Hardware substitutions
│   └── test-plan.md             Testing procedures
├── src/                         Main application and FreeRTOS tasks
│   ├── main.c                   Application entry point
│   ├── sensor_task.c             Sensor acquisition task
│   ├── monitor_task.c            Monitoring and classification task
│   ├── notify_task.c             Notification delivery task
│   ├── status_store.c             Shared plant status
│   └── app_types.h                Shared data structures
├── test/                        Native unit tests
│   ├── test_dht/
│   ├── test_format/
│   ├── test_json/
│   ├── test_logic/
│   ├── test_notify_result/
│   ├── test_policy/
│   ├── test_retry/
│   └── test_state/
├── config.example                Example configuration
├── platformio.ini                PlatformIO project settings
├── sdkconfig.defaults             Default ESP-IDF settings
├── partitions.csv                 Flash partition layout
└── README.md                      Project documentation
```
---
## 🚀 Getting Started

Follow these steps to set up the project, configure your credentials, and prepare the ESP32 for testing.

### Prerequisites

#### Software

- Visual Studio Code
- PlatformIO IDE extension
- Git
- ESP-IDF framework through PlatformIO
- GCC or MinGW for running native unit tests

#### Hardware

- ESP32 DevKit V1 (ESP-WROOM-32)
- DHT11 temperature and humidity sensor
- Potentiometer for simulated soil moisture
- Breadboard and jumper wires
- USB data cable

#### Network and Accounts

- 2.4 GHz Wi-Fi network without a captive login page
- Telegram bot created through [@BotFather](https://t.me/BotFather)
- Gmail account with 2-Step Verification and an App Password
- WhatsApp Cloud API test number with a registered recipient

> [!NOTE]
> A Wi-Fi connection is required for notification delivery. The system can still build and perform local monitoring without network credentials.

### 1. Clone the Repository

Open a terminal and run:

```bash
git clone https://github.com/candiceguinoo/BCA152_Smart-Plant-Monitoring.git
cd BCA152_Smart-Plant-Monitoring
```

Open the project folder in Visual Studio Code and allow PlatformIO to initialize the project.

### 2. Prepare the Hardware

Connect the ESP32, DHT11, and potentiometer according to the project's pin configuration.

> [!NOTE]
> The potentiometer is used to simulate soil moisture readings during testing. Hardware substitutions are documented in [`docs/hardware-substitutions.md`](docs/hardware-substitutions.md).

### 3. Configure Credentials

Create a local file named `src/secrets.h` using `config.example` as your reference.

Configure the following credentials:

| Configuration | Purpose |
|---|---|
| `WIFI_SSID` | Wi-Fi network name |
| `WIFI_PASSWORD` | Wi-Fi password |
| `TELEGRAM_BOT_TOKEN` | Telegram bot authentication |
| `TELEGRAM_CHAT_ID` | Telegram notification recipient |
| `SMTP_USER` | Gmail account |
| `SMTP_APP_PASSWORD` | Gmail App Password |
| `SMTP_TO` | Email recipient |
| `WHATSAPP_TOKEN` | WhatsApp Cloud API access token |
| `WHATSAPP_PHONE_ID` | WhatsApp Phone Number ID |
| `WHATSAPP_TO` | WhatsApp notification recipient |

Check the exact configuration names in `config.example` before adding them to `src/secrets.h`.

### 4. Verify Credential Protection

Make sure the credentials file is excluded from Git:

```bash
git check-ignore -v src/secrets.h
```

The command should display the `.gitignore` rule that excludes the file.

> [!WARNING]
> **Protect Your Credentials**
>
> Never commit `src/secrets.h`, API tokens, passwords, or other files containing real credentials. Use placeholder values in `config.example` and keep your actual credentials in the local secrets file.

### 5. Build and Upload

After completing the setup:

1. Connect the ESP32 to your computer.
2. Select the correct PlatformIO environment.
3. Build the project.
4. Upload the firmware to the ESP32.
5. Open the serial monitor to check the system output.

> [!NOTE]
> The firmware can build without `src/secrets.h`, but network notifications will be disabled. The system can still perform local sensor monitoring.

---
## 🛠️ Building the Project

Open the project folder in Visual Studio Code with PlatformIO installed.

Build the ESP32 firmware:

```powershell
pio run -e esp32dev
```

Upload the firmware to the ESP32:

```powershell
pio run -e esp32dev -t upload
```

Open the serial monitor (baud rate 115200):

```powershell
pio device monitor
```

> [!NOTE]
> **Development Framework**
>
> This project uses the ESP-IDF framework through PlatformIO. It does not use the Arduino framework.

---
## 📸 Actual Implementation and Notification Demonstration

The system was implemented and tested using a physical ESP32 DevKit V1. The screenshots show the system in operation and the successful delivery of plant monitoring notifications.

## 📱 Notification Demonstrations

The system sends plant monitoring alerts through **Telegram, Gmail, and WhatsApp**, as shown in the terminal logs and received messages below.

### 🖥️ Notification Delivery Logs

<p align="center">
  <img src="https://github.com/user-attachments/assets/06cffedc-954e-4d2e-b3c8-c3c467bb993e"
       alt="Terminal logs showing notification delivery through Telegram, Gmail, and WhatsApp"
       width="90%">
</p>

<p align="center">
  <em>Terminal output showing the notification delivery process across all three channels.</em>
</p>

### 📬 Received Notifications

<table>
  <tr>
    <th align="center">Telegram</th>
    <th align="center">Gmail</th>
    <th align="center">WhatsApp</th>
  </tr>
  <tr>
    <td align="center">
      <img src="https://github.com/user-attachments/assets/61e584ac-7851-4152-924a-b81765a680ff"
           alt="Telegram notification"
           width="100%">
    </td>
    <td align="center">
      <img src="https://github.com/user-attachments/assets/c4741155-dfcc-4132-a521-d3a14e45299c"
           alt="Gmail notification"
           width="100%">
    </td>
    <td align="center">
      <img src="https://github.com/user-attachments/assets/506a772b-0a1d-4b2c-bd4b-128abc1d2377"
           alt="WhatsApp notification"
           width="100%">
    </td>
  </tr>
</table>

<p align="center">
  <em>Plant monitoring reports received through Telegram, Gmail, and WhatsApp.</em>
</p>

> [!NOTE]
> **WhatsApp Messaging Window**
>
> Before receiving WhatsApp notifications, send a message (e.g., "Hi") from your personal WhatsApp account to the configured Meta test number to activate the 24-hour messaging window.

---
## ✅ Unit Testing

Host-native unit tests are used to verify hardware-independent application logic without requiring the physical ESP32.

Run the tests using:

```powershell
pio test -e native
```

The project includes eight test suites:

| Test Suite | Test Cases | Coverage |
|:---|:---:|:---|
| `test_dht` | 7 | DHT11 frame decoding and validation |
| `test_format` | 9 | Notification subject and message formatting |
| `test_json` | 9 | JSON escaping and formatting |
| `test_logic` | 10 | Moisture conversion, ADC validation, sensor validity, and stale detection |
| `test_notify_result` | 5 | HTTP status handling and notification retry decisions |
| `test_policy` | 13 | State transitions, confirmation policy, and cool-down |
| `test_retry` | 6 | Retry delay and backoff behavior |
| `test_state` | 16 | Soil state management |
| **Total** | **75** | **All tests passed** |

### Test Results

**Recorded Result: 75 test cases passed successfully.**

The screenshot below shows the successful execution of the native unit tests.

<p align="center">
  <img
    src="https://github.com/user-attachments/assets/57024749-a627-4108-bd5b-47badaa23312"
    alt="Terminal output showing all 75 unit tests passing"
    width="850"
  />
</p>

<p align="center">
  <em>Figure: Successful execution of all 75 host-native unit tests.</em>
</p>

> [!NOTE]
> Test logs and detailed results are available in [`docs/results/`](docs/results/).

---
## 🔍 Static Code Analysis

| Check | Result | Evidence |
|:---|:---:|:---|
| cppcheck (warning, style, performance, portability) on 21 C files in `src/` and `components/` | No findings | [`static-analysis-run1.txt`](docs/results/static-analysis-run1.txt), [`static-analysis-run2.txt`](docs/results/static-analysis-run2.txt) |
| PlatformIO `pio check` with `unusedFunction` | 7 low-severity items, reviewed as false positives | [`static-analysis-unused.txt`](docs/results/static-analysis-unused.txt), [`static-analysis-pio-check.txt`](docs/results/static-analysis-pio-check.txt) |
| Compiler warnings (`-Wall -Wextra`) during clean rebuild | 0 warnings | [`compiler-warnings.txt`](docs/results/compiler-warnings.txt), [`compiler-build-full.txt`](docs/results/compiler-build-full.txt) |

> [!NOTE]
> **Analysis Scope**
>
> PlatformIO `pio check` analyzes `src/` only. The `components/` directory was analyzed separately using cppcheck.

> [!NOTE]
> **Additional Documentation**
>
> Further analysis details and reviews are available in [`docs/results/`](docs/results/).

---
## 🧪 Functional Verification

All functional tests were performed on the physical ESP32 board. Test logs and screenshots are available in [`docs/results/`](docs/results/), while the complete test plan is documented in [`docs/test-plan.md`](docs/test-plan.md).

| Test | Description | Result | Evidence |
|:---|:---|:---:|:---|
| T1 | Startup and sensor monitoring | ✅ PASS | [`t1-startup.txt`](docs/results/t1-startup.txt) |
| T2 | Moisture calibration and DRY/WET classification | ✅ PASS | [`t2-dry-wet.txt`](docs/results/t2-dry-wet.txt) |
| T3 | Invalid sensor reading detection | ✅ PASS | [`t3-invalid-adc.txt`](docs/results/t3-invalid-adc.txt), [`t3-dht-before-fix.txt`](docs/results/t3-dht-before-fix.txt), [`t3-dht-after-fix.txt`](docs/results/t3-dht-after-fix.txt) |
| T4 | Notification policy and cool-down | ✅ PASS | [`t4-cooldown.txt`](docs/results/t4-cooldown.txt) |
| T5 | Loss of connectivity | ⚠️ PARTIAL | [`t6-wifi-outage.txt`](docs/results/t6-wifi-outage.txt), [`wifi-backoff-wrong-ssid.txt`](docs/results/wifi-backoff-wrong-ssid.txt), [`wifi-connect.txt`](docs/results/wifi-connect.txt) |
| T6 | Service error and retry handling | ✅ PASS | [`t6-service-error.txt`](docs/results/t6-service-error.txt) |
| T7 | Gmail, WhatsApp, and Telegram delivery | ✅ PASS | [`t7-three-channel-delivery.txt`](docs/results/t7-three-channel-delivery.txt), [`telegram-esp32.png`](docs/results/telegram-esp32.png), [`gmail-email-received.png`](docs/results/gmail-email-received.png), [`whatsapp-esp32-received.png`](docs/results/whatsapp-esp32-received.png) |
| T8 | Restart and recovery | ✅ PASS | [`t8-restart-recovery.txt`](docs/results/t8-restart-recovery.txt) |

> [!NOTE]
> **Service Error Testing**
>
> HTTP 429 rate-limit handling was covered by unit tests but was not reproduced during live hardware testing.

---
## 💡 Engineering Decisions

The following design decisions were made during the development of the Smart Plant Monitoring System.

| Decision | Reason |
|---|---|
| **ESP-IDF instead of Arduino** | Provides direct access to FreeRTOS, ESP32 hardware interfaces, and ESP-IDF networking components. It is also required by the project brief. |
| **FreeRTOS Task Separation** | Separates sensor acquisition, monitoring, and notification delivery to prevent network operations from directly blocking sensor acquisition. |
| **Queue-Based Communication** | Uses FreeRTOS queues to transfer sensor samples and notification events between independent tasks. |
| **Hysteresis and Confirmation** | Uses three consecutive valid readings and a 5% hysteresis band to reduce false status changes caused by unstable sensor readings. |
| **Notification Cool-down** | Applies a 15-minute cool-down to prevent repeated notifications for the same soil state. |
| **Three Notification Channels** | Uses Gmail, WhatsApp, and Telegram for notification delivery. X integration was excluded because its API access requires a paid subscription. |
| **Hardware Substitution** | Uses a potentiometer and DHT11 because the originally intended capacitive soil moisture sensor and DHT22 were unavailable. |

---
## ⚠️ Limitations

- The potentiometer simulates soil moisture and does not directly measure actual soil conditions.
- The DHT11 is used instead of the DHT22 and has lower measurement precision.
- Soil moisture calibration depends on the sensor setup and should be repeated when wiring or supply conditions change.
- Wi-Fi is required for remote notification delivery.
- Notification delivery depends on the availability and authentication requirements of external services.
- WhatsApp plain-text delivery is subject to the WhatsApp Cloud API messaging rules.
- The captured Wi-Fi outage test did not fully demonstrate successful reconnection, so T5 remains partially verified.
- HTTP 429 was not reproduced during the live service-error test; related retry behavior is covered by unit tests.

---
## 🔮 Future Improvements

- Replace the potentiometer with a calibrated capacitive soil moisture sensor.
- Use a DHT22 or more accurate temperature and humidity sensor.
- Improve long-term sensor calibration and monitoring.
- Add a dashboard for viewing historical sensor readings.
- Improve offline notification handling and delivery recovery.
- Add X (Twitter) integration for plant monitoring updates and alerts.
- Add more comprehensive automated hardware integration tests.
- Introduce additional monitoring and reporting features.

---
## 📚 References and Acknowledgments

### References

- Espressif ESP-IDF Programming Guide: [https://docs.espressif.com/projects/esp-idf/](https://docs.espressif.com/projects/esp-idf/)
- PlatformIO ESP-IDF Documentation: [https://docs.platformio.org/en/latest/frameworks/espidf.html](https://docs.platformio.org/en/latest/frameworks/espidf.html)
- Telegram Bot API: [https://core.telegram.org/bots/api](https://core.telegram.org/bots/api)
- Meta WhatsApp Cloud API Documentation: [https://developers.facebook.com/documentation/business-messaging/whatsapp/get-started](https://developers.facebook.com/documentation/business-messaging/whatsapp/get-started)
- Google App Passwords: [https://support.google.com/accounts/answer/185833](https://support.google.com/accounts/answer/185833)
- DHT11 datasheet for timing and operating ranges
- Unity test framework and cppcheck documentation

### Acknowledgments

Asst. Prof. Paul Rodolf P. Castor, M.Sc.

AI assistance (Claude, by Anthropic, and ChatGPT, by OpenAI) was used for setup guidance, code review, troubleshooting, and documentation drafting. The hardware implementation, testing, and results are my own.
