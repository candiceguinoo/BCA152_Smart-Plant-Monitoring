# Data-Flow Diagram (Level 1)

The diagram illustrates how sensor readings are acquired, validated, classified, and processed to generate and deliver plant monitoring notifications.

```mermaid
flowchart LR
    subgraph INPUT["Sensor Inputs"]
        DHT["DHT11<br/>Temperature and Humidity"]
        POT["Potentiometer<br/>Simulated Soil Moisture"]
    end

    subgraph PROCESS["Data Processing"]
        ACQUIRE["1. Acquire<br/>Read sensors every 5 seconds"]

        VALIDATE["2. Validate and Convert<br/>Check readings and convert values"]

        CLASSIFY["3. Classify<br/>Determine soil condition<br/>Apply hysteresis"]

        POLICY["4. Notification Policy<br/>Evaluate notification events"]

        SEND["5. Format and Send<br/>Retry handling, TLS and timeouts"]
    end

    D1["D1: Calibration and Thresholds"]
    D2["D2: Last State and Cooldown"]

    WIFI["Wi-Fi and SNTP Readiness<br/>Connection and time synchronization"]

    INVALID["Invalid Readings<br/>Flagged and excluded from normal reports"]

    subgraph SERVICES["Notification Recipients"]
        GMAIL["Gmail"]
        WA["WhatsApp"]
        TG["Telegram"]
    end

    DHT -->|"Raw temperature and humidity"| ACQUIRE
    POT -->|"Raw ADC readings"| ACQUIRE

    ACQUIRE -->|"Raw readings"| VALIDATE

    D1 -->|"Calibration settings"| VALIDATE
    D1 -->|"Threshold settings"| CLASSIFY

    VALIDATE -->|"Valid, calibrated readings"| CLASSIFY
    VALIDATE -->|"Invalid readings"| INVALID

    CLASSIFY -->|"Soil state and reading"| POLICY
    D2 <-->|"Previous state and cooldown"| POLICY

    POLICY -->|"Notification event and reason"| SEND

    WIFI -.->|"Network and time readiness"| SEND

    SEND --> GMAIL
    SEND --> WA
    SEND --> TG
```