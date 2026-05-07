#ifndef QUEUE_VEC2_H
#define QUEUE_VEC2_H

#include <stdint.h>

typedef struct queue_vec2_item {
    struct queue_vec2_item *next;
    int8_t x, y;
} queue_vec2_item;

typedef struct {
    queue_vec2_item *front, *back;
} queue_vec2;

int queue_vec2_init(queue_vec2 *q);
int queue_vec2_free(queue_vec2 *q);

int queue_vec2_push(queue_vec2 *q, const int8_t x, const int8_t y);
int queue_vec2_pop(queue_vec2 *q, int8_t *x, int8_t *y);

#endif