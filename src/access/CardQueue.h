#ifndef ACCESS_CARDQUEUE_H
#define ACCESS_CARDQUEUE_H

/*
 * Package: Access
 * POSIX message queue between tNFC (push) and tAccess (pop).
 * pop() blocks inside mq_receive until a card arrives, so tAccess
 * sleeps without using the CPU.
 */

#include <mqueue.h>
#include <string>

class CardQueue {
public:
    CardQueue();                            // creates/opens the queue
    ~CardQueue();                           // closes and removes the queue

    CardQueue(const CardQueue&) = delete;
    CardQueue& operator=(const CardQueue&) = delete;

    bool isReady() const;
    void push(const std::string& cardID);   // called by tNFC
    std::string pop();                      // called by tAccess (blocks)

private:
    mqd_t mq;
    bool open();
};

#endif // ACCESS_CARDQUEUE_H
