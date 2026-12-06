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

