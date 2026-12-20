#include "cli_args.h"
#include "unity.h"
#include <stdbool.h>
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

static void test_uint_function(void)
{
    char text1[3] = "32";
    char text2[4] = "32x";
    char text3[4] = "sdf";
    char text4[4] = "-21";
    bool test_bool = false;
    uint32_t ans = 0;
    test_bool = cli_args_to_u32(text1, 0, 100, &ans);
    TEST_ASSERT_EQUAL_UINT32(32, ans);
    TEST_ASSERT_TRUE(test_bool);
    test_bool = cli_args_to_u32(text1, 0, 32, &ans);
    TEST_ASSERT_EQUAL_UINT32(32, ans);
    TEST_ASSERT_TRUE(test_bool);
    test_bool = cli_args_to_u32(text1, 0, 20, &ans);
    TEST_ASSERT_FALSE(test_bool);
    test_bool = cli_args_to_u32(text1, 50, 60, &ans);
    TEST_ASSERT_FALSE(test_bool);
    test_bool = cli_args_to_u32(text2, 0, 100, &ans);
    TEST_ASSERT_FALSE(test_bool);
    test_bool = cli_args_to_u32(text3, 0, 100, &ans);
    TEST_ASSERT_FALSE(test_bool);
    test_bool = cli_args_to_u32(text4, 0, 100, &ans);
    TEST_ASSERT_FALSE(test_bool);
    test_bool = cli_args_to_u32("", 0, 20, &ans);
    TEST_ASSERT_FALSE(test_bool);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_cli_args_split);
    RUN_TEST(test_command);
    RUN_TEST(test_whole_command);
    RUN_TEST(test_uint_function);
    return UNITY_END();
}