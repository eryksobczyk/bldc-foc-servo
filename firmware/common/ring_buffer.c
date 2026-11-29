#include "ring_buffer.h"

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
    rb->head = idx;
    return true;
}

bool rb_get(ring_buffer_t *rb, uint8_t *byte)
{

    if (rb->head == rb->tail) {
        return false;
    }
    *byte = rb->buf[rb->tail];
    size_t idx = rb->tail + 1;
    if (idx >= rb->size) {
        idx = 0;
    }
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