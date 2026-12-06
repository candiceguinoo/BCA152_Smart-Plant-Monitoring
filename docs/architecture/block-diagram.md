# System Block Diagram

The diagram illustrates the main hardware and software components of the Smart Plant Monitoring System and their interactions.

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
