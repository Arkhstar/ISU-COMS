#include <stdlib.h>

#include "queue_vec2.h"

// initialize a vector2 queue struct.
//
// Parameters:
//  - queue_vec2 *q:    a pointer to the vector2 queue struct
//      to initialize.
//
// Returns:
//  - int:  success flag.
int queue_vec2_init(queue_vec2 *q) {
    q->back = NULL;
    q->front = NULL;
    return 0;
}

// delete a vector2 queue struct. frees all queued items.
//
// Parameters:
//  - queue_vec2 *q:    a pointer to the vector2 queue struct
//      to delete.
//
// Returns:
//  - int:  success flag.
int queue_vec2_free(queue_vec2 *q) {
    queue_vec2_item *tmp;
    while (q->front) {
        tmp = q->front;
        q->front = q->front->next;
        free(tmp);
    }
    return 0;
}

// add a new item to the back of the vector2 queue, constructed
// as the pair (x, y).
//
// Parameters:
//  - queue_vec2 *q:    a pointer to the vector2 queue struct.
//  - int8_t x: the first value of the vector2.
//  - int8_t y: the second value of the vector2.
//
// Returns:
//  - int:  success flag.
//      0:  successfully added item.
//      -1: failed to allocate memory for item.
int queue_vec2_push(queue_vec2 *q, const int8_t x, const int8_t y) {
    queue_vec2_item *tmp;
    if (!(tmp = malloc(sizeof (*tmp)))) {
        return -1;
    }
    tmp->x = x;
    tmp->y = y;
    tmp->next = NULL;
    if (!q->back) {
        q->front = tmp;
    }
    else {
        q->back->next = tmp;
    }
    q->back = tmp;
    return 0;
}

// removes the first item from the front of the vector2 queue.
//
// Parameters:
//  - queue_vec2 *q:    a pointer to the vector2 queue struct.
//  - int8_t *x: out parameter. stores the 'x' value of the
//      removed vector2 on success.
//  - int8_t *y: out parameter. stores the 'y' value of the
//      removed vector2 on success.
//
// Returns:
//  - int:  success flag.
//      0:  successfully removed item.
//      -1: failed, queue is empty.
int queue_vec2_pop(queue_vec2 *q, int8_t *x, int8_t *y) {
    queue_vec2_item *tmp;
    if (!q->front) {
        return -1;
    }
    *x = q->front->x;
    *y = q->front->y;
    tmp = q->front;
    q->front = q->front->next;
    free(tmp);
    return 0;
}