#include "ring_buffer.h"
#include <stdatomic.h>

void rb_init(ring_buffer_t *rb, uint8_t *storage, size_t size)
{
    rb->buf = storage;
    rb->size = size;
    rb->head = 0;
    rb->tail = 0;
}

bool rb_put(ring_buffer_t *rb, uint8_t byte)
{
    size_t idx = rb->head + 1;
    if (idx >= rb->size) {
        idx = 0;
    }
    if (idx == rb->tail) {
        return false;
    }
    rb->buf[rb->head] = byte;
    atomic_signal_fence(memory_order_release); // change idx after putting data
    rb->head = idx;
    return true;
}

bool rb_get(ring_buffer_t *rb, uint8_t *byte)
{

    if (rb->head == rb->tail) {
        return false;
    }
    atomic_signal_fence(memory_order_acquire); // read data after seeing head
    *byte = rb->buf[rb->tail];
    size_t idx = rb->tail + 1;
    if (idx >= rb->size) {
        idx = 0;
    }
    atomic_signal_fence(memory_order_release); // write new idx after reading data
    rb->tail = idx;
    return true;
}

size_t rb_count(const ring_buffer_t *rb)
{
    size_t head = rb->head;
    size_t tail = rb->tail;

    if (head >= tail) {
        return head - tail;
    }
    return rb->size - tail + head;
}

size_t rb_free(const ring_buffer_t *rb) { return rb->size - 1 - rb_count(rb); }

size_t rb_peek_contiguous(const ring_buffer_t *rb, const uint8_t **data)
{
    size_t head = rb->head;
    size_t tail = rb->tail;

    *data = &rb->buf[tail];
    atomic_signal_fence(memory_order_acquire); // hand out data only after seeing head
    if (head >= tail) {
        return head - tail;
    } else {
        return rb->size - tail;
    }
}

void rb_consume(ring_buffer_t *rb, size_t n)
{
    size_t idx = rb->tail + n;
    if (idx >= rb->size) {
        idx -= rb->size;
    }
    atomic_signal_fence(memory_order_release); // publish tail after data was read
    rb->tail = idx;
}