# FreeRTOS Task Diagram

The diagram illustrates the FreeRTOS task architecture, inter-task communication, shared resources, and network synchronization of the Smart Plant Monitoring System.

```mermaid
flowchart LR
    subgraph TASKS["FreeRTOS Task Architecture"]
        direction LR

        SENSOR["sensor_task<br/>Priority 5 · Stack 4 KB<br/>Reads DHT11 and ADC1<br/>Runs every 5 seconds"]

        SQ[("sensor_queue<br/>reading_t copies")]

        MONITOR["monitor_task<br/>Priority 4 · Stack 4 KB<br/>Calibrate, validate, classify<br/>Hysteresis and 3-read confirmation"]

        NQ[("notify_queue<br/>event_t copies")]

        NOTIFY["notify_task<br/>Priority 3 · Stack 8–10 KB<br/>Notification policy<br/>Cooldown, retries and TLS"]

        SENSOR --> SQ
        SQ --> MONITOR
        MONITOR --> NQ
        NQ --> NOTIFY
    end

    subgraph SHARED["Shared Resources"]
        MUTEX["latest_reading_mutex<br/>Protects shared latest reading"]
    end

    MONITOR <-.-> MUTEX
    MUTEX -.-> NOTIFY

    subgraph NETWORK["Network Management"]
        WIFI["wifi_manager<br/>ESP Event Handler<br/>Reconnection with Backoff"]

        SYNC["SNTP<br/>Time Synchronization"]

        EVENT["wifi_event_group<br/>WIFI_CONNECTED_BIT<br/>TIME_SYNCED_BIT"]

        WIFI -->|"On GOT_IP"| SYNC
        WIFI -->|"Sets connection bit"| EVENT
        SYNC -->|"Sets time sync bit"| EVENT
    end

    EVENT -.->|"xEventGroupWaitBits"| NOTIFY

    subgraph SERVICES["Notification Services"]
        GMAIL["Gmail"]
        WA["WhatsApp"]
        TG["Telegram"]
    end

    NOTIFY --> GMAIL
    NOTIFY --> WA
    NOTIFY --> TG
```
