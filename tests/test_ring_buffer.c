#include "ring_buffer.h"
#include "unity.h"

static uint8_t storage[8];
static ring_buffer_t rb;

void setUp(void) { rb_init(&rb, storage, sizeof storage); } /* runs before each test */
void tearDown(void) {}

static void test_empty_after_init(void)
{
    uint8_t byte;
    TEST_ASSERT_EQUAL_UINT(0, rb_count(&rb));
    TEST_ASSERT_FALSE(rb_get(&rb, &byte));
}

static void test_put_then_get_returns_same_byte(void)
{
    uint8_t byte = 0;
    TEST_ASSERT_TRUE(rb_put(&rb, 0xA5));
    TEST_ASSERT_TRUE(rb_get(&rb, &byte));
    TEST_ASSERT_EQUAL_HEX8(0xA5, byte);
}

static void test_put_fails_when_full(void)
{
    uint8_t byte = 0;
    for (size_t i = 0; i < sizeof storage - 1; i++) {
        TEST_ASSERT_TRUE(rb_put(&rb, i));
    }
    TEST_ASSERT_FALSE(rb_put(&rb, byte));
    TEST_ASSERT_EQUAL_UINT(sizeof storage - 1, rb_count(&rb));
    TEST_ASSERT_TRUE(rb_get(&rb, &byte));
    TEST_ASSERT_EQUAL_UINT(0, byte);
}

static void test_fifo_order(void)
{
    uint8_t byte = 0;
    TEST_ASSERT_TRUE(rb_put(&rb, 1));
    TEST_ASSERT_TRUE(rb_put(&rb, 2));
    TEST_ASSERT_TRUE(rb_put(&rb, 3));

    TEST_ASSERT_TRUE(rb_get(&rb, &byte));
    TEST_ASSERT_EQUAL_HEX8(1, byte);
    TEST_ASSERT_TRUE(rb_get(&rb, &byte));
    TEST_ASSERT_EQUAL_HEX8(2, byte);
    TEST_ASSERT_TRUE(rb_get(&rb, &byte));
    TEST_ASSERT_EQUAL_HEX8(3, byte);

    TEST_ASSERT_FALSE(rb_get(&rb, &byte));
}

static void test_wraparound(void)
{
    uint8_t next_in = 0;
    uint8_t next_out = 0;
    uint8_t byte = 0;

    for (int i = 0; i < 20; i++) {
        for (int j = 0; j < 3; j++) {
            TEST_ASSERT_TRUE(rb_put(&rb, next_in));
            next_in++;
        }
        for (int j = 0; j < 3; j++) {
            TEST_ASSERT_TRUE(rb_get(&rb, &byte));
            TEST_ASSERT_EQUAL_HEX8(next_out, byte);
            next_out++;
        }
    }
}

static void test_count_after_wrap(void)
{
    uint8_t byte = 0;

    for (int i = 0; i < 6; i++) {
        TEST_ASSERT_TRUE(rb_put(&rb, i));
    }
    for (int i = 0; i < 5; i++) {
        TEST_ASSERT_TRUE(rb_get(&rb, &byte));
    }
    for (int i = 0; i < 4; i++) {
        TEST_ASSERT_TRUE(rb_put(&rb, i));
    }
    TEST_ASSERT_EQUAL_UINT(5, rb_count(&rb));
}

static void test_free(void)
{
    uint8_t byte = 0;
    for (int i = 0; i < 3; i++) {
        TEST_ASSERT_TRUE(rb_put(&rb, i));
    }
    TEST_ASSERT_EQUAL_UINT(4, rb_free(&rb));
    for (int i = 0; i < 4; i++) {
        TEST_ASSERT_TRUE(rb_put(&rb, i));
    }
    TEST_ASSERT_EQUAL_UINT(0, rb_free(&rb));
    TEST_ASSERT_TRUE(rb_get(&rb, &byte));
    TEST_ASSERT_EQUAL_UINT(1, rb_free(&rb));
    TEST_ASSERT_TRUE(rb_put(&rb, 1));
    TEST_ASSERT_EQUAL_UINT(0, rb_free(&rb));
    TEST_ASSERT_FALSE(rb_put(&rb, 1));
}

static void test_peek_contiguous_with_wrap(void)
{
    const uint8_t *data = NULL;
    size_t len = 0;
    uint8_t byte = 0;
    for (int i = 0; i < 7; i++) {
        TEST_ASSERT_TRUE(rb_put(&rb, i));
    }
    len = rb_peek_contiguous(&rb, &data);
    TEST_ASSERT_EQUAL_UINT(7, len);
    TEST_ASSERT_EQUAL_PTR(&storage[0], data);
    TEST_ASSERT_TRUE(rb_get(&rb, &byte));
    TEST_ASSERT_TRUE(rb_get(&rb, &byte));
    TEST_ASSERT_TRUE(rb_put(&rb, 1));
    TEST_ASSERT_TRUE(rb_put(&rb, 1));
    len = rb_peek_contiguous(&rb, &data);
    TEST_ASSERT_EQUAL_UINT(6, len);
    TEST_ASSERT_EQUAL_PTR(&storage[2], data);
}

static void test_consume(void)
{
    const uint8_t *data = NULL;
    size_t len = 0;
    for (int i = 0; i < 7; i++) {
        TEST_ASSERT_TRUE(rb_put(&rb, i));
    }
    len = rb_peek_contiguous(&rb, &data);
    rb_consume(&rb, len);
    TEST_ASSERT_EQUAL_UINT(7, rb.tail);
    TEST_ASSERT_EQUAL_UINT(0, rb_count(&rb));
    TEST_ASSERT_TRUE(rb_put(&rb, 1));
    TEST_ASSERT_TRUE(rb_put(&rb, 1));
    len = rb_peek_contiguous(&rb, &data);
    rb_consume(&rb, len);
    TEST_ASSERT_EQUAL_UINT(0, rb.tail);
    TEST_ASSERT_EQUAL_UINT(1, rb_count(&rb));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_empty_after_init);
    RUN_TEST(test_put_then_get_returns_same_byte);
    RUN_TEST(test_put_fails_when_full);
    RUN_TEST(test_fifo_order);
    RUN_TEST(test_wraparound);
    RUN_TEST(test_count_after_wrap);
    RUN_TEST(test_free);
    RUN_TEST(test_peek_contiguous_with_wrap);
    RUN_TEST(test_consume);
    return UNITY_END();
}