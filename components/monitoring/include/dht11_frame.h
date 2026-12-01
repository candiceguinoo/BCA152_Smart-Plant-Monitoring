#pragma once
#include <stdint.h>

typedef enum {
    DHT11_OK = 0,
    DHT11_ERR_ARG,          /* bad pointer or driver not initialised */
    DHT11_ERR_GPIO,         /* GPIO configuration failed */
    DHT11_ERR_TOO_SOON,     /* called again within the 1 s minimum interval */
    DHT11_ERR_NO_RESPONSE,  /* sensor never answered the start signal */
    DHT11_ERR_TIMEOUT,      /* a bit edge did not arrive in time */
    DHT11_ERR_CHECKSUM      /* 40 bits received but the checksum does not match */
} dht11_err_t;

/* A data pulse longer than this is a 1 (about 70 us), otherwise a 0 (about 27 us). */
#define DHT11_BIT_THRESHOLD_US 40

const char *dht11_err_name(dht11_err_t e);

/* Classifies one bit from the length of its high pulse. */
int dht11_bit_from_high_us(uint32_t high_us);

/* bytes: humidity int, humidity dec, temperature int, temperature dec, checksum.
 * Outputs are written only when the checksum is valid. */
dht11_err_t dht11_decode_frame(const uint8_t bytes[5], int *temp_c, int *rh_pct);