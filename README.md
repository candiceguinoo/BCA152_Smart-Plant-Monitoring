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

## Table of Contents

- [Project Overview](#project-overview)
- [Features](#features)
- [Learning Objectives](#learning-objectives)
- [System Architecture](#system-architecture)
- [FreeRTOS Architecture](#freertos-architecture)
- [Hardware / Simulated Components](#hardware--simulated-components)
- [Pin Configuration](#pin-configuration)
- [Task Design](#task-design)
- [Inter-Task Communication](#inter-task-communication)
- [State Machine](#state-machine)
- [Repository Structure](#repository-structure)
- [Getting Started](#getting-started)
- [Building the Project](#building-the-project)
- [Running the Wokwi Simulation](#running-the-wokwi-simulation)
- [Unit Testing](#unit-testing)
- [Static Code Analysis](#static-code-analysis)
- [Functional Verification](#functional-verification)
- [Engineering Decisions](#engineering-decisions)
- [Limitations](#limitations)
- [Future Improvements](#future-improvements)
- [References and Acknowledgments](#references-and-acknowledgments)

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

The system follows a modular architecture that separates sensor acquisition, monitoring logic, and Internet communication.

Sensor readings are collected by `sensor_task` and transferred to `monitor_task` through a queue. The monitoring task validates the readings, calculates the soil moisture percentage, determines the plant's condition, and generates notification events when necessary.

The `notify_task` receives these events and sends notifications through Telegram, Gmail, and WhatsApp.

### System Architecture Diagram

```mermaid
flowchart TD
    subgraph INPUT["Sensor Inputs"]
        DHT["DHT11<br/>Temperature and Humidity"]
        POT["Potentiometer<br/>Soil Moisture Simulation"]
    end

    subgraph PROCESSING["FreeRTOS Processing"]
        SENSOR["sensor_task<br/>Priority 5"]
        SQ[("sensor_queue")]
        MONITOR["monitor_task<br/>Priority 4"]
        NQ[("notify_queue")]
        NOTIFY["notify_task<br/>Priority 3"]
        STORE[("status_store<br/>Mutex")]
    end

    subgraph NETWORK["Network Services"]
        WIFI["Wi-Fi Manager + SNTP"]
        EVENT["Event Group"]
    end

    subgraph CHANNELS["Notification Channels"]
        TG["Telegram<br/>HTTPS"]
        GM["Gmail<br/>SMTP / TLS"]
        WA["WhatsApp<br/>Cloud API / HTTPS"]
    end

    DHT --> SENSOR
    POT --> SENSOR
    SENSOR --> SQ
    SQ --> MONITOR
    MONITOR <--> STORE
    MONITOR --> NQ
    NQ --> NOTIFY

    WIFI --> EVENT
    EVENT --> NOTIFY

    NOTIFY --> TG
    NOTIFY --> GM
    NOTIFY --> WA
```

---

## 🏗️ System Architecture

The system is divided into three main stages: **Sensor Acquisition**, **Monitoring and Processing**, and **Notification Delivery**.

```mermaid
flowchart TD
    subgraph INPUT["🌡️ Sensor Inputs"]
        DHT["DHT11<br/>Temperature & Humidity"]
        SOIL["Potentiometer<br/>Soil Moisture Simulation"]
    end

    subgraph ACQUISITION["📥 Sensor Acquisition"]
        HAL["ESP32 Sensor HAL"]
        SENSOR["Sensor Task<br/>Reads every 5 seconds"]
        SQUEUE[("sensor_queue")]
    end

    subgraph PROCESSING["🧠 Monitoring & Processing"]
        MONITOR["Monitor Task<br/>Validate & Process Readings"]
        CLASSIFY["Soil Classification<br/>DRY / NORMAL / WET"]
        STATUS[("Status Store<br/>Mutex Protected")]
        NQUEUE[("notify_queue")]
    end

    subgraph DELIVERY["📬 Notification Delivery"]
        NOTIFY["Notify Task<br/>Format & Send Alerts"]
        GMAIL["Gmail<br/>SMTP"]
        WHATSAPP["WhatsApp<br/>Cloud API"]
        TELEGRAM["Telegram<br/>Bot API"]
    end

    WIFI["Wi-Fi Manager<br/>Connection & Reconnection"]
    TIME["SNTP<br/>Time Synchronization"]

    DHT --> HAL
    SOIL --> HAL
    HAL --> SENSOR
    SENSOR --> SQUEUE
    SQUEUE --> MONITOR
    MONITOR --> CLASSIFY
    CLASSIFY --> STATUS
    CLASSIFY --> NQUEUE
    NQUEUE --> NOTIFY

    NOTIFY --> GMAIL
    NOTIFY --> WHATSAPP
    NOTIFY --> TELEGRAM

    WIFI -.-> NOTIFY
    TIME -.-> NOTIFY

    style INPUT fill:#E8F5E9,stroke:#43A047,color:#1B5E20
    style ACQUISITION fill:#E3F2FD,stroke:#1E88E5,color:#0D47A1
    style PROCESSING fill:#FFF3E0,stroke:#FB8C00,color:#E65100
    style DELIVERY fill:#F3E5F5,stroke:#8E24AA,color:#4A148C



