#include "unity.h"
#include <string.h>
#include "retry.c"
#include "notify_result.c"

void setUp(void) {}
void tearDown(void) {}

void test_http_status_mapping(void)
{
    TEST_ASSERT_EQUAL_INT(NOTIFY_OK, notify_result_from_http(200));
    TEST_ASSERT_EQUAL_INT(NOTIFY_OK, notify_result_from_http(204));
    TEST_ASSERT_EQUAL_INT(NOTIFY_ERR_AUTH, notify_result_from_http(401));
    TEST_ASSERT_EQUAL_INT(NOTIFY_ERR_AUTH, notify_result_from_http(403));
    TEST_ASSERT_EQUAL_INT(NOTIFY_ERR_RATE_LIMIT, notify_result_from_http(429));
    TEST_ASSERT_EQUAL_INT(NOTIFY_ERR_REJECTED, notify_result_from_http(400));
    TEST_ASSERT_EQUAL_INT(NOTIFY_ERR_REJECTED, notify_result_from_http(404));
    TEST_ASSERT_EQUAL_INT(NOTIFY_ERR_REJECTED, notify_result_from_http(302));
    TEST_ASSERT_EQUAL_INT(NOTIFY_ERR_SERVER, notify_result_from_http(500));
    TEST_ASSERT_EQUAL_INT(NOTIFY_ERR_SERVER, notify_result_from_http(503));
    TEST_ASSERT_EQUAL_INT(NOTIFY_ERR_TRANSPORT, notify_result_from_http(0));
    TEST_ASSERT_EQUAL_INT(NOTIFY_ERR_TRANSPORT, notify_result_from_http(-1));
}

void test_only_transient_errors_are_retried(void)
{
    TEST_ASSERT_TRUE(notify_result_retryable(NOTIFY_ERR_TRANSPORT));
    TEST_ASSERT_TRUE(notify_result_retryable(NOTIFY_ERR_NO_NETWORK));
    TEST_ASSERT_TRUE(notify_result_retryable(NOTIFY_ERR_RATE_LIMIT));
    TEST_ASSERT_TRUE(notify_result_retryable(NOTIFY_ERR_SERVER));
    TEST_ASSERT_FALSE(notify_result_retryable(NOTIFY_OK));
    TEST_ASSERT_FALSE(notify_result_retryable(NOTIFY_ERR_AUTH));
    TEST_ASSERT_FALSE(notify_result_retryable(NOTIFY_ERR_REJECTED));
    TEST_ASSERT_FALSE(notify_result_retryable(NOTIFY_ERR_NOT_CONFIGURED));
    TEST_ASSERT_FALSE(notify_result_retryable(NOTIFY_ERR_BUFFER));
}

void test_retry_delay_grows_and_is_capped(void)
{
    TEST_ASSERT_EQUAL_INT(2000, notify_retry_delay_ms(NOTIFY_ERR_TRANSPORT, 0));
    TEST_ASSERT_EQUAL_INT(4000, notify_retry_delay_ms(NOTIFY_ERR_TRANSPORT, 1));
    TEST_ASSERT_EQUAL_INT(8000, notify_retry_delay_ms(NOTIFY_ERR_TRANSPORT, 2));
    TEST_ASSERT_EQUAL_INT(20000, notify_retry_delay_ms(NOTIFY_ERR_TRANSPORT, 10));
}

void test_rate_limit_waits_at_least_ten_seconds(void)
{
    TEST_ASSERT_EQUAL_INT(10000, notify_retry_delay_ms(NOTIFY_ERR_RATE_LIMIT, 0));
    TEST_ASSERT_EQUAL_INT(10000, notify_retry_delay_ms(NOTIFY_ERR_RATE_LIMIT, 1));
    TEST_ASSERT_EQUAL_INT(20000, notify_retry_delay_ms(NOTIFY_ERR_RATE_LIMIT, 10));
}

void test_names_are_meaningful(void)
{
    TEST_ASSERT_EQUAL_STRING("ok", notify_result_name(NOTIFY_OK));
    TEST_ASSERT_TRUE(strstr(notify_result_name(NOTIFY_ERR_AUTH), "token") != NULL);
    TEST_ASSERT_EQUAL_STRING("unknown", notify_result_name((notify_result_t)99));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_http_status_mapping);
    RUN_TEST(test_only_transient_errors_are_retried);
    RUN_TEST(test_retry_delay_grows_and_is_capped);
    RUN_TEST(test_rate_limit_waits_at_least_ten_seconds);
    RUN_TEST(test_names_are_meaningful);
    return UNITY_END();
}