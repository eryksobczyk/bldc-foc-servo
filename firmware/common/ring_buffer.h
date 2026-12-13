#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t *buf;
    size_t size;
    volatile size_t head; /* next write position */
    volatile size_t tail; /* next read position */
} ring_buffer_t;

void rb_init(ring_buffer_t *rb, uint8_t *storage, size_t size);
bool rb_put(ring_buffer_t *rb, uint8_t byte);  /* false when full */
bool rb_get(ring_buffer_t *rb, uint8_t *byte); /* false when empty */
size_t rb_count(const ring_buffer_t *rb);
size_t rb_free(const ring_buffer_t *rb);
size_t rb_peek_contiguous(const ring_buffer_t *rb, const uint8_t **data);
void rb_consume(ring_buffer_t *rb, size_t n); // n <= rb_count(rb)

#endif /* RING_BUFFER_H */