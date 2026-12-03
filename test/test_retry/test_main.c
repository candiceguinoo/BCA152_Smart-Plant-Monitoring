#include "unity.h"
#include "retry.c"

void setUp(void) {}
void tearDown(void) {}

void test_backoff_doubles_each_attempt(void)
{
    TEST_ASSERT_EQUAL_INT(1000, retry_backoff_ms(0, 1000, 30000));
    TEST_ASSERT_EQUAL_INT(2000, retry_backoff_ms(1, 1000, 30000));
    TEST_ASSERT_EQUAL_INT(4000, retry_backoff_ms(2, 1000, 30000));
    TEST_ASSERT_EQUAL_INT(8000, retry_backoff_ms(3, 1000, 30000));
    TEST_ASSERT_EQUAL_INT(16000, retry_backoff_ms(4, 1000, 30000));
}

void test_backoff_is_capped(void)
{
    TEST_ASSERT_EQUAL_INT(30000, retry_backoff_ms(5, 1000, 30000));   /* 32000 capped */
    TEST_ASSERT_EQUAL_INT(30000, retry_backoff_ms(6, 1000, 30000));
}

void test_backoff_never_overflows(void)
{
    TEST_ASSERT_EQUAL_INT(30000, retry_backoff_ms(50, 1000, 30000));
    TEST_ASSERT_EQUAL_INT(30000, retry_backoff_ms(100000, 1000, 30000));
    TEST_ASSERT_EQUAL_INT(2000000000, retry_backoff_ms(1000, 1000, 2000000000));
}

void test_backoff_negative_attempt_uses_base(void)
{
    TEST_ASSERT_EQUAL_INT(1000, retry_backoff_ms(-3, 1000, 30000));
}

void test_backoff_sanitises_bad_parameters(void)
{
    TEST_ASSERT_EQUAL_INT(1, retry_backoff_ms(0, 0, 30000));
    TEST_ASSERT_EQUAL_INT(1, retry_backoff_ms(3, -5, 1));
    TEST_ASSERT_EQUAL_INT(5000, retry_backoff_ms(4, 5000, 100));     /* max below base -> base */
}

void test_backoff_is_monotonic(void)
{
    int prev = 0;
    for (int a = 0; a < 40; a++) {
        int d = retry_backoff_ms(a, 500, 20000);
        TEST_ASSERT_TRUE(d >= prev);
        TEST_ASSERT_TRUE(d <= 20000);
        prev = d;
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_backoff_doubles_each_attempt);
    RUN_TEST(test_backoff_is_capped);
    RUN_TEST(test_backoff_never_overflows);
    RUN_TEST(test_backoff_negative_attempt_uses_base);
    RUN_TEST(test_backoff_sanitises_bad_parameters);
    RUN_TEST(test_backoff_is_monotonic);
    return UNITY_END();
}