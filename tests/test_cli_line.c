#include "cli_line.h"
#include "unity.h"
#include <string.h>

static cli_line_t line;

void setUp(void) { cli_line_reset(&line); }
void tearDown(void) {}

static void test_line_delete(void)
{
    TEST_ASSERT_EQUAL(CLI_LINE_ADDED, cli_line_feed(&line, 'h'));
    TEST_ASSERT_EQUAL(CLI_LINE_ADDED, cli_line_feed(&line, 'e'));
    TEST_ASSERT_EQUAL(CLI_LINE_ADDED, cli_line_feed(&line, 'x'));
    TEST_ASSERT_EQUAL(CLI_LINE_ADDED, cli_line_feed(&line, 'x'));
    TEST_ASSERT_EQUAL(CLI_LINE_ERASED, cli_line_feed(&line, (char)0x7F));
    TEST_ASSERT_EQUAL(CLI_LINE_ERASED, cli_line_feed(&line, (char)0x08));
    TEST_ASSERT_EQUAL(CLI_LINE_ADDED, cli_line_feed(&line, 'l'));
    TEST_ASSERT_EQUAL(CLI_LINE_ADDED, cli_line_feed(&line, 'p'));
    TEST_ASSERT_EQUAL(CLI_LINE_READY, cli_line_feed(&line, '\n'));
    TEST_ASSERT_EQUAL_CHAR_ARRAY("help", line.buf, 5);
}
static void test_delete_empty_buf(void)
{
    TEST_ASSERT_EQUAL(CLI_LINE_IGNORED, cli_line_feed(&line, (char)0x7F));
    TEST_ASSERT_EQUAL(0, line.len);
}

static void test_ignore(void)
{
    TEST_ASSERT_EQUAL(CLI_LINE_IGNORED, cli_line_feed(&line, (char)0x01));
}

static void test_overflow(void)
{
    for (size_t i = 0; i < CLI_LINE_MAX; i++) {
        TEST_ASSERT_EQUAL(CLI_LINE_ADDED, cli_line_feed(&line, 'h'));
    }
    TEST_ASSERT_EQUAL(CLI_LINE_IGNORED, cli_line_feed(&line, 'h'));
    TEST_ASSERT_EQUAL(CLI_LINE_TOO_LONG, cli_line_feed(&line, '\r'));
    TEST_ASSERT_EQUAL(CLI_LINE_IGNORED, cli_line_feed(&line, '\n'));

    for (size_t i = 0; i < CLI_LINE_MAX; i++) {
        TEST_ASSERT_EQUAL(CLI_LINE_ADDED, cli_line_feed(&line, 'h'));
    }
    TEST_ASSERT_EQUAL(CLI_LINE_IGNORED, cli_line_feed(&line, 'h'));
    TEST_ASSERT_EQUAL(CLI_LINE_ERASED, cli_line_feed(&line, (char)0x7F));
    TEST_ASSERT_EQUAL(CLI_LINE_READY, cli_line_feed(&line, '\n'));
    TEST_ASSERT_EQUAL((size_t)CLI_LINE_MAX - 1, strlen(line.buf));
}

static void test_new_line(void)
{
    TEST_ASSERT_EQUAL(CLI_LINE_ADDED, cli_line_feed(&line, 'h'));
    TEST_ASSERT_EQUAL(CLI_LINE_ADDED, cli_line_feed(&line, 'e'));
    TEST_ASSERT_EQUAL(CLI_LINE_ADDED, cli_line_feed(&line, 'l'));
    TEST_ASSERT_EQUAL(CLI_LINE_ADDED, cli_line_feed(&line, 'p'));
    TEST_ASSERT_EQUAL(CLI_LINE_READY, cli_line_feed(&line, '\r'));
    TEST_ASSERT_EQUAL_CHAR_ARRAY("help", line.buf, 5);
    TEST_ASSERT_EQUAL(CLI_LINE_IGNORED, cli_line_feed(&line, '\n'));
}

static void test_enter(void)
{
    TEST_ASSERT_EQUAL(CLI_LINE_ADDED, cli_line_feed(&line, 'h'));
    TEST_ASSERT_EQUAL(CLI_LINE_ADDED, cli_line_feed(&line, 'e'));
    TEST_ASSERT_EQUAL(CLI_LINE_ADDED, cli_line_feed(&line, 'l'));
    TEST_ASSERT_EQUAL(CLI_LINE_ADDED, cli_line_feed(&line, 'p'));
    TEST_ASSERT_EQUAL(CLI_LINE_READY, cli_line_feed(&line, '\n'));
    TEST_ASSERT_EQUAL_CHAR_ARRAY("help", line.buf, 5);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_line_delete);
    RUN_TEST(test_delete_empty_buf);
    RUN_TEST(test_ignore);
    RUN_TEST(test_overflow);
    RUN_TEST(test_new_line);
    RUN_TEST(test_enter);
    return UNITY_END();
}