#pragma once
#include <mqueue.h>
#include "common/Types.h"
using namespace std;

// POSIX message queue between tNFC (push) and tAccess (pop sleeps until a card arrives).
class CardQueue {
private:
	mqd_t mq;							// descriptor of the message queue

public:
	CardQueue();						// creates (opens) the queue
	~CardQueue();						// closes and removes the queue
	bool isReady();						// true if the queue was opened
	void push(const string& cardID);	// sends a card ID (used by tNFC)
	string pop();						// waits for a card ID (used by tAccess)
};
