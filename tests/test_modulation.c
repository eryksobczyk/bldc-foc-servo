#include "modulation.h"
#include "unity.h"
#include <math.h>

#define HALF_PI 1.57079633f

static modulation_duty_t duty = {0};

void setUp(void) { duty = (modulation_duty_t){0}; }
void tearDown(void) {}

static void test_modulation_amplitude_zero(void)
{
    duty = modulation_sine(3, 0);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, duty.u);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, duty.v);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, duty.w);
}

static void test_modulation(void)
{
    duty = modulation_sine(HALF_PI, 1);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, duty.u);
    TEST_ASSERT_EQUAL_FLOAT(0.25f, duty.v);
    TEST_ASSERT_EQUAL_FLOAT(0.25f, duty.w);
}

static void test_nan(void)
{
    duty = modulation_sine(HALF_PI, NAN);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, duty.u);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, duty.v);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, duty.w);
}

static void test_overflow(void)
{
    duty = modulation_sine(HALF_PI, 2);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, duty.u);
    TEST_ASSERT_EQUAL_FLOAT(0.25f, duty.v);
    TEST_ASSERT_EQUAL_FLOAT(0.25f, duty.w);
    duty = (modulation_duty_t){0};
    duty = modulation_sine(3, -2);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, duty.u);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, duty.v);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, duty.w);
}

static void test_work(void)
{
    modulation_duty_t duties[100] = {0};
    float angle = 0.0f;
    for (size_t i = 0; i < 100; i++) {
        duties[i] = modulation_sine(angle, 1);
        angle += 0.1f;
    }
    for (size_t i = 0; i < 100; i++) {
        TEST_ASSERT_FLOAT_WITHIN(0.5f, 0.5f, duties[i].u);
        TEST_ASSERT_FLOAT_WITHIN(0.5f, 0.5f, duties[i].v);
        TEST_ASSERT_FLOAT_WITHIN(0.5f, 0.5f, duties[i].w);
        TEST_ASSERT_EQUAL_FLOAT(0.5f, (duties[i].u + duties[i].v + duties[i].w) / 3.0f);
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_modulation_amplitude_zero);
    RUN_TEST(test_modulation);
    RUN_TEST(test_nan);
    RUN_TEST(test_overflow);
    RUN_TEST(test_work);
    return UNITY_END();
}