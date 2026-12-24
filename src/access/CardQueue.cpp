#include <cstdio>
#include <fcntl.h>
#include "access/CardQueue.h"

const char* QUEUE_NAME = "/slra_cards";	// name of the queue in /dev/mqueue
const int MESSAGE_SIZE = 16;			// 8 hex chars + '\0' fit with room to spare

CardQueue::CardQueue() {
	// queue attributes: up to 10 cards waiting, 16 bytes each
	struct mq_attr attr = {};
	attr.mq_maxmsg = 10;
	attr.mq_msgsize = MESSAGE_SIZE;

	// remove an old queue (so it starts empty) and create a new one
	mq_unlink(QUEUE_NAME);
	mq = mq_open(QUEUE_NAME, O_CREAT | O_RDWR, 0600, &attr);
	if (mq == (mqd_t) -1) {
		printf("CardQueue: cannot create the queue %s\n", QUEUE_NAME);
	}
}

CardQueue::~CardQueue() {
	mq_close(mq);			// pair of mq_open
	mq_unlink(QUEUE_NAME);	// deletes the queue from the system
}

bool CardQueue::isReady() {
	return mq != (mqd_t) -1;
}

void CardQueue::push(const string& cardID) {
	mq_send(mq, cardID.c_str(), cardID.size() + 1, 0);	// +1 sends the '\0' too
}

string CardQueue::pop() {
	char buffer[MESSAGE_SIZE] = "";
	mq_receive(mq, buffer, MESSAGE_SIZE, NULL);		// blocks (no busy-waiting) until a card arrives
	return buffer;
}
