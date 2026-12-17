#include "access/CardQueue.h"

#include <cstdio>
#include <fcntl.h>

#define QUEUE_NAME   "/slra_cards"
#define MESSAGE_SIZE 16

CardQueue::CardQueue()
{
    struct mq_attr attr = {};
    attr.mq_maxmsg = 10;
    attr.mq_msgsize = MESSAGE_SIZE;

    mq_unlink(QUEUE_NAME);          // start with an empty queue
    mq = mq_open(QUEUE_NAME, O_CREAT | O_RDWR, 0600, &attr);
    if (mq == (mqd_t) -1) {
        perror("CardQueue: mq_open");
    }
}

CardQueue::~CardQueue()
{
    mq_close(mq);
    mq_unlink(QUEUE_NAME);
}

bool CardQueue::isReady()
{
    return mq != (mqd_t) -1;
}

void CardQueue::push(const string& cardID)
{
    mq_send(mq, cardID.c_str(), cardID.size() + 1, 0);   // +1 sends the '\0' too
}

string CardQueue::pop()
{
    char buffer[MESSAGE_SIZE] = "";
    mq_receive(mq, buffer, MESSAGE_SIZE, NULL);           // sleeps until a card arrives
    return buffer;
}
