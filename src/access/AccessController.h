#pragma once
#include "access/AccessValidator.h"
#include "access/CardQueue.h"
#include "access/DoorTimer.h"
//#include "database/DatabaseEngine.h"
//#include "device/Door.h"

// Body of tAccess: waits for a card, validates it, opens (or not) the door and starts the timer.
class AccessController {
private:
	CardQueue& queue;				// cards sent by tNFC
	AccessValidator validator;		// decides GRANTED / DENIED / NO_RESERVATION
	Door& door;						// LED + lock
	DoorTimer& timer;				// resets the door after a few seconds

	//void handleCard(const string& cardID);								// validates one card and controls the door
	void printResult(const string& cardID, AccessResult result);		// writes the card and the result on the console

public:
	AccessController(CardQueue& queue, DatabaseEngine& db, Door& door, DoorTimer& timer);
	void run();						// thread loop, never returns
};
