#include "angle.h"
#include "unity.h"

#define TWO_PI 6.28318530718f

void setUp(void) {}
void tearDown(void) {}

static void test_angle_wrap(void)
{
    float ans = 0;
    ans = angle_wrap_rad(0);
    TEST_ASSERT_EQUAL_FLOAT(0, ans);
    ans = angle_wrap_rad(TWO_PI);
    TEST_ASSERT_EQUAL_FLOAT(0, ans);
    ans = angle_wrap_rad(TWO_PI + (0.5f * TWO_PI));
    TEST_ASSERT_EQUAL_FLOAT(0.5f * TWO_PI, ans);
    ans = angle_wrap_rad(TWO_PI / (-4.0f));
    TEST_ASSERT_EQUAL_FLOAT((TWO_PI + (0.5f * TWO_PI)) / 2.0f, ans);
    ans = angle_wrap_rad(-1e-8f);
    TEST_ASSERT_EQUAL_FLOAT(0, ans);
    ans = angle_wrap_rad((50.0f * TWO_PI) + 0.1f);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.1f, ans);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_angle_wrap);
    return UNITY_END();
}