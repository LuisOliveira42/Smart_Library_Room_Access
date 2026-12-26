#include <cstdio>
#include "access/AccessController.h"

AccessController::AccessController(CardQueue& queue, DatabaseEngine& db, Door& door, DoorTimer& timer) :queue(queue), validator(db), door(door), timer(timer) {}

void AccessController::run() {
	while (true) {
		string cardID = queue.pop();	// sleeps here until tNFC sends a card
		//handleCard(cardID);
		AccessResult result = validator.validate(cardID, time(NULL));
		door.apply(result);
		timer.arm();
		printResult(cardID, result);
	}
}

//void AccessController::handleCard(const string& cardID) {
	// decide, show it on the LED/lock and start the timer to reset the door
//	AccessResult result = validator.validate(cardID, time(NULL));
//	door.apply(result);
//	timer.arm();
//	printResult(cardID, result);
//}

void AccessController::printResult(const string& cardID, AccessResult result) {
	string text = "DENIED";
	if (result == ACCESS_GRANTED) {
		text = "GRANTED";
	}
	else if (result == ACCESS_NO_RESERVATION) {
		text = "NO_RESERVATION";
	}
	printf("Card %s: %s\n", cardID.c_str(), text.c_str());
}
