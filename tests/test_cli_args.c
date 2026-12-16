#include "cli_args.h"
#include "unity.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static char line[17] = "  pwm \t0.2  set ";
static char *argv[CLI_ARGS_MAX];

void setUp(void)
{
    strcpy(line, "  pwm \t0.2  set ");
    memset(argv, 0, sizeof(argv));
}
void tearDown(void) {}

static void test_cli_args_split(void)
{
    size_t ans = 0;
    ans = cli_args_split(line, argv, 2);
    TEST_ASSERT_EQUAL(3, ans);
    TEST_ASSERT_EQUAL_STRING("pwm", argv[0]);
    TEST_ASSERT_EQUAL_STRING("0.2", argv[1]);
    for (uint8_t i = 2; i < CLI_ARGS_MAX; i++) {
        TEST_ASSERT_NULL(argv[i]);
    }
    char line2[1] = "";
    memset(argv, 0, sizeof(argv));
    ans = cli_args_split(line2, argv, 2);
    TEST_ASSERT_EQUAL(0, ans);
    char line3[4] = "   ";
    memset(argv, 0, sizeof(argv));
    ans = cli_args_split(line3, argv, 2);
    TEST_ASSERT_EQUAL(0, ans);
}

static void test_command(void)
{
    size_t ans = 0;
    char line4[5] = "help";
    ans = cli_args_split(line4, argv, 2);
    TEST_ASSERT_EQUAL(1, ans);
    TEST_ASSERT_EQUAL_STRING("help", argv[0]);
}

static void test_whole_command(void)
{
    size_t ans = 0;
    ans = cli_args_split(line, argv, 3);
    TEST_ASSERT_EQUAL(3, ans);
    TEST_ASSERT_EQUAL_STRING("pwm", argv[0]);
    TEST_ASSERT_EQUAL_STRING("0.2", argv[1]);
    TEST_ASSERT_EQUAL_STRING("set", argv[2]);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_cli_args_split);
    RUN_TEST(test_command);
    RUN_TEST(test_whole_command);
    return UNITY_END();
}