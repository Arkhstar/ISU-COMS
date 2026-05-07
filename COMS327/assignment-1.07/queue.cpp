#include "queue.h"

Queue::Queue() : front(nullptr), back(nullptr) {}

Queue::~Queue() {
    QueueItem *tmp;
    while (this->front) {
        tmp = this->front;
        this->front = this->front->next;
        delete tmp;
    }
}

const bool Queue::push(const std::int8_t x, const std::int8_t y) {
    QueueItem *tmp = nullptr;
    if (!(tmp = new QueueItem)) {
        return false;
    }
    tmp->x = x;
    tmp->y = y;
    tmp->next = nullptr;
    if (!this->back) {
        this->front = tmp;
    }
    else {
        this->back->next = tmp;
    }
    this->back = tmp;
    return true;
}

const bool Queue::pop(std::int8_t &x, std::int8_t &y) {
    QueueItem *tmp;
    if (!this->front) {
        return false;
    }
    tmp = this->front;
    x = tmp->x;
    y = tmp->y;
    this->front = this->front->next;
    if (!this->front) {
        this->back = nullptr;
    }
    delete tmp;
    return true;
}