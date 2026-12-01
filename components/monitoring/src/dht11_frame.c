#include <stddef.h>
#include "dht11_frame.h"

const char *dht11_err_name(dht11_err_t e)
{
    switch (e) {
    case DHT11_OK:              return "ok";
    case DHT11_ERR_ARG:         return "bad argument or driver not initialised";
    case DHT11_ERR_GPIO:        return "GPIO configuration failed";
    case DHT11_ERR_TOO_SOON:    return "read attempted within 1 s of the last one";
    case DHT11_ERR_NO_RESPONSE: return "no response from sensor (check wiring and pull-up)";
    case DHT11_ERR_TIMEOUT:     return "timeout while reading bits";
    case DHT11_ERR_CHECKSUM:    return "checksum mismatch";
    default:                    return "unknown error";
    }
}

int dht11_bit_from_high_us(uint32_t high_us)
{
    return high_us > DHT11_BIT_THRESHOLD_US ? 1 : 0;
}

dht11_err_t dht11_decode_frame(const uint8_t bytes[5], int *temp_c, int *rh_pct)
{
    if (bytes == NULL || temp_c == NULL || rh_pct == NULL) {
        return DHT11_ERR_ARG;
    }

    uint8_t sum = (uint8_t)(bytes[0] + bytes[1] + bytes[2] + bytes[3]);
    if (sum != bytes[4]) {
        return DHT11_ERR_CHECKSUM;
    }

    *rh_pct = bytes[0];
    *temp_c = bytes[2];
    return DHT11_OK;
}