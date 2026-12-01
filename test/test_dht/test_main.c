#include "unity.h"
#include "dht11_frame.c"

void setUp(void) {}
void tearDown(void) {}

void test_decode_valid_frame(void)
{
    const uint8_t b[5] = { 55, 0, 28, 0, 83 };
    int t = -1, h = -1;
    TEST_ASSERT_EQUAL_INT(DHT11_OK, dht11_decode_frame(b, &t, &h));
    TEST_ASSERT_EQUAL_INT(28, t);
    TEST_ASSERT_EQUAL_INT(55, h);
}

void test_decode_checksum_wraps_at_8_bits(void)
{
    const uint8_t b[5] = { 200, 0, 100, 0, 44 };    /* 300 & 0xFF = 44 */
    int t = 0, h = 0;
    TEST_ASSERT_EQUAL_INT(DHT11_OK, dht11_decode_frame(b, &t, &h));
    TEST_ASSERT_EQUAL_INT(100, t);
    TEST_ASSERT_EQUAL_INT(200, h);
}

void test_decode_bad_checksum_leaves_outputs_untouched(void)
{
    const uint8_t b[5] = { 55, 0, 28, 0, 84 };
    int t = -7, h = -9;
    TEST_ASSERT_EQUAL_INT(DHT11_ERR_CHECKSUM, dht11_decode_frame(b, &t, &h));
    TEST_ASSERT_EQUAL_INT(-7, t);
    TEST_ASSERT_EQUAL_INT(-9, h);
}

void test_decode_null_arguments(void)
{
    const uint8_t b[5] = { 55, 0, 28, 0, 83 };
    int t, h;
    TEST_ASSERT_EQUAL_INT(DHT11_ERR_ARG, dht11_decode_frame(NULL, &t, &h));
    TEST_ASSERT_EQUAL_INT(DHT11_ERR_ARG, dht11_decode_frame(b, NULL, &h));
    TEST_ASSERT_EQUAL_INT(DHT11_ERR_ARG, dht11_decode_frame(b, &t, NULL));
}

void test_bit_classification(void)
{
    TEST_ASSERT_EQUAL_INT(0, dht11_bit_from_high_us(26));
    TEST_ASSERT_EQUAL_INT(0, dht11_bit_from_high_us(28));
    TEST_ASSERT_EQUAL_INT(0, dht11_bit_from_high_us(40));
    TEST_ASSERT_EQUAL_INT(1, dht11_bit_from_high_us(41));
    TEST_ASSERT_EQUAL_INT(1, dht11_bit_from_high_us(70));
}

void test_bits_assemble_into_bytes(void)
{
    /* 0x37 = 55 = 0011 0111, pulse lengths in microseconds */
    const uint32_t pulses[8] = { 27, 27, 70, 70, 27, 70, 70, 70 };
    uint8_t value = 0;
    for (int i = 0; i < 8; i++) {
        value = (uint8_t)((value << 1) | dht11_bit_from_high_us(pulses[i]));
    }
    TEST_ASSERT_EQUAL_INT(55, value);
}

void test_error_names_are_meaningful(void)
{
    TEST_ASSERT_EQUAL_STRING("ok", dht11_err_name(DHT11_OK));
    TEST_ASSERT_EQUAL_STRING("checksum mismatch", dht11_err_name(DHT11_ERR_CHECKSUM));
    TEST_ASSERT_TRUE(dht11_err_name(DHT11_ERR_NO_RESPONSE) != NULL);
    TEST_ASSERT_EQUAL_STRING("unknown error", dht11_err_name((dht11_err_t)99));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_decode_valid_frame);
    RUN_TEST(test_decode_checksum_wraps_at_8_bits);
    RUN_TEST(test_decode_bad_checksum_leaves_outputs_untouched);
    RUN_TEST(test_decode_null_arguments);
    RUN_TEST(test_bit_classification);
    RUN_TEST(test_bits_assemble_into_bytes);
    RUN_TEST(test_error_names_are_meaningful);
    return UNITY_END();
}