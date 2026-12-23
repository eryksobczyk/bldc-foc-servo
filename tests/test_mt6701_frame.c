#include "mt6701_frame.h"
#include "unity.h"
#include <stdbool.h>
#include <stdint.h>

void setUp(void) {}
void tearDown(void) {}

static void test_crc6(void)
{
    TEST_ASSERT_EQUAL_HEX16(0x03, mt6701_crc6(0x00001));
    TEST_ASSERT_EQUAL_HEX16(0x06, mt6701_crc6(0x00002));
    TEST_ASSERT_EQUAL_HEX16(0x29, mt6701_crc6(0x20000));
    TEST_ASSERT_EQUAL_HEX16(0x0E, mt6701_crc6(0x3FFFF));
}

static void test_frame_decode(void)
{
    mt6701_frame_t frame = {0};
    mt6701_frame_decode(0x0002, 0x1800, &frame);
    TEST_ASSERT_EQUAL_UINT16(1, frame.angle_raw);
    TEST_ASSERT_EQUAL_UINT8(0, frame.status);
    TEST_ASSERT_EQUAL(true, frame.crc_ok);
    mt6701_frame_decode(0x4000, 0x1480, &frame);
    TEST_ASSERT_EQUAL_UINT16(8192, frame.angle_raw);
    TEST_ASSERT_EQUAL_UINT8(0, frame.status);
    TEST_ASSERT_EQUAL(true, frame.crc_ok);
    mt6701_frame_decode(0xFFFF, 0xFFFF, &frame);
    TEST_ASSERT_EQUAL_UINT16(16383, frame.angle_raw);
    TEST_ASSERT_EQUAL_UINT8(15, frame.status);
    TEST_ASSERT_EQUAL(false, frame.crc_ok);
    mt6701_frame_decode(0x2469, 0x0500, &frame);
    TEST_ASSERT_EQUAL_UINT16(0x1234, frame.angle_raw);
    TEST_ASSERT_EQUAL_UINT8(8, frame.status);
    TEST_ASSERT_EQUAL(true, frame.crc_ok);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_crc6);
    RUN_TEST(test_frame_decode);
    return UNITY_END();
}