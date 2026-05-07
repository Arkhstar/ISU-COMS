#ifndef _QUEUE_H
#define _QUEUE_H

#include <cstdint>

class Queue {
private:
    class QueueItem {
    public:
        QueueItem() {}
        ~QueueItem() {}
        QueueItem *next;
        std::int8_t x, y;
    };

    QueueItem *front, *back;

public:
    Queue();
    ~Queue();

    const bool push(const std::int8_t x, const std::int8_t y);
    const bool pop(std::int8_t &x, std::int8_t &y);
};

#endif