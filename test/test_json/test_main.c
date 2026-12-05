#include "unity.h"
#include <string.h>
#include "json_text.c"

void setUp(void) {}
void tearDown(void) {}

void test_plain_text_unchanged(void)
{
    char out[64];
    TEST_ASSERT_EQUAL_INT(11, json_escape("hello world", out, sizeof out));
    TEST_ASSERT_EQUAL_STRING("hello world", out);
}

void test_alert_message_unchanged(void)
{
    char out[200];
    const char *msg = "[plant-01] ALERT | Soil: DRY (0 %) | Temp: 22 C | Humidity: 50 %RH";
    TEST_ASSERT_EQUAL_INT((int)strlen(msg), json_escape(msg, out, sizeof out));
    TEST_ASSERT_EQUAL_STRING(msg, out);
}

void test_quotes_and_backslash_escaped(void)
{
    char out[64];
    json_escape("a\"b\\c", out, sizeof out);
    TEST_ASSERT_EQUAL_STRING("a\\\"b\\\\c", out);
}

void test_newline_tab_return_escaped(void)
{
    char out[64];
    json_escape("l1\nl2\tx\r", out, sizeof out);
    TEST_ASSERT_EQUAL_STRING("l1\\nl2\\tx\\r", out);
}

void test_other_control_characters_use_unicode_escape(void)
{
    char out[64];
    json_escape("a\x01" "b", out, sizeof out);
    TEST_ASSERT_EQUAL_STRING("a\\u0001b", out);
}

void test_utf8_passes_through(void)
{
    char out[64];
    const char *s = "temp 22\xC2\xB0" "C";    /* degree sign */
    TEST_ASSERT_EQUAL_INT((int)strlen(s), json_escape(s, out, sizeof out));
    TEST_ASSERT_EQUAL_STRING(s, out);
}

void test_exact_fit_and_overflow(void)
{
    char out[6];
    TEST_ASSERT_EQUAL_INT(5, json_escape("abcde", out, sizeof out));
    TEST_ASSERT_EQUAL_INT(-1, json_escape("abcdef", out, sizeof out));
    TEST_ASSERT_EQUAL_INT(5, (int)strlen(out));         /* still terminated */
    char tiny[3];
    TEST_ASSERT_EQUAL_INT(-1, json_escape("a\"b", tiny, sizeof tiny));  /* escape does not fit */
}

void test_bad_arguments(void)
{
    char out[8];
    TEST_ASSERT_EQUAL_INT(-1, json_escape(NULL, out, sizeof out));
    TEST_ASSERT_EQUAL_INT(-1, json_escape("x", NULL, 8));
    TEST_ASSERT_EQUAL_INT(-1, json_escape("x", out, 0));
}

void test_empty_string(void)
{
    char out[4];
    TEST_ASSERT_EQUAL_INT(0, json_escape("", out, sizeof out));
    TEST_ASSERT_EQUAL_STRING("", out);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_plain_text_unchanged);
    RUN_TEST(test_alert_message_unchanged);
    RUN_TEST(test_quotes_and_backslash_escaped);
    RUN_TEST(test_newline_tab_return_escaped);
    RUN_TEST(test_other_control_characters_use_unicode_escape);
    RUN_TEST(test_utf8_passes_through);
    RUN_TEST(test_exact_fit_and_overflow);
    RUN_TEST(test_bad_arguments);
    RUN_TEST(test_empty_string);
    return UNITY_END();
}