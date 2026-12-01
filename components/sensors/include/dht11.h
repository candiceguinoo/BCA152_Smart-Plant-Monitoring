#pragma once
#include "dht11_frame.h"

/* DHT11 on a single GPIO (open-drain with pull-up). The data line needs an
 * external pull-up of 4.7 to 10 kOhm unless the module already has one. */
dht11_err_t dht11_init(int gpio);

/* One measurement. Blocks about 30 ms, of which about 5 ms with interrupts
 * disabled on the calling core. Returns DHT11_ERR_TOO_SOON if called again
 * within 1 s. Outputs are written only on DHT11_OK. */
dht11_err_t dht11_read(int *temp_c, int *rh_pct);