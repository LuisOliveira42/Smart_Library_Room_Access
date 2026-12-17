#ifndef ACCESS_CARDQUEUE_H
#define ACCESS_CARDQUEUE_H

// POSIX message queue from tNFC (push) to tAccess (pop blocks until a card arrives).

#include <mqueue.h>
#include "common/Types.h"

class CardQueue {
public:
    CardQueue();                    // creates the queue
    ~CardQueue();                   // closes and removes the queue

    bool isReady();
    void push(const string& cardID);
    string pop();

private:
    mqd_t mq;
};

#endif
