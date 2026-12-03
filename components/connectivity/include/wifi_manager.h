#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Event group bits, also usable by other modules through the wait helpers below. */
#define WIFI_CONNECTED_BIT    (1U << 0)   /* station has an IP address */
#define WIFI_TIME_SYNCED_BIT  (1U << 1)   /* SNTP has set the system clock */

/* Starts Wi-Fi in station mode and returns immediately. Reconnection with
 * exponential backoff and SNTP time sync happen in the background.
 * Returns false if ssid is empty or initialisation fails. */
bool wifi_manager_start(const char *ssid, const char *password);

bool wifi_manager_is_connected(void);
bool wifi_manager_is_time_synced(void);

/* Block up to timeout_ms for the condition. Return true if it became true. */
bool wifi_manager_wait_connected(uint32_t timeout_ms);
bool wifi_manager_wait_time_synced(uint32_t timeout_ms);