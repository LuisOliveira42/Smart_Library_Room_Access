#include "access/CardQueue.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>

static const char* QUEUE_NAME = "/slra_cards";  // name of the queue in the system
static const long  MAX_MESSAGES = 10;            // cards waiting at most
static const long  MESSAGE_SIZE = 16;            // "A1B2C3D4" + '\0' fits easily

CardQueue::CardQueue() : mq((mqd_t) -1)
{
    open();
}

CardQueue::~CardQueue()
{
    if (mq != (mqd_t) -1) {
        mq_close(mq);
        mq_unlink(QUEUE_NAME);              // removes the queue from the system
    }
}

bool CardQueue::open()
{
    struct mq_attr attr;
    std::memset(&attr, 0, sizeof(attr));
    attr.mq_maxmsg = MAX_MESSAGES;
    attr.mq_msgsize = MESSAGE_SIZE;

    mq_unlink(QUEUE_NAME);                  // old queue left by a crash -> start empty
    mq = mq_open(QUEUE_NAME, O_CREAT | O_RDWR, 0600, &attr);
    if (mq == (mqd_t) -1) {
        std::fprintf(stderr, "CardQueue: cannot open %s: %s\n", QUEUE_NAME, std::strerror(errno));
    }
    return mq != (mqd_t) -1;
}

bool CardQueue::isReady() const
{
    return mq != (mqd_t) -1;
}

void CardQueue::push(const std::string& cardID)
{
    /* +1 also sends the '\0', so pop() gets a normal C string */
    if (mq_send(mq, cardID.c_str(), cardID.size() + 1, 0) != 0) {
        std::fprintf(stderr, "CardQueue: send failed: %s\n", std::strerror(errno));
    }
}

std::string CardQueue::pop()
{
    char buffer[MESSAGE_SIZE];
    std::string cardID;

    if (mq_receive(mq, buffer, MESSAGE_SIZE, nullptr) > 0) {
        buffer[MESSAGE_SIZE - 1] = '\0';    // safety: always end the string
        cardID = buffer;
    }
    return cardID;                          // empty if the receive failed
}
