#include <cstdio>
#include "access/AccessController.h"

AccessController::AccessController(CardQueue& queue, DatabaseEngine& db, Door& door, DoorTimer& timer) :queue(queue), validator(db), door(door), timer(timer) {}

void AccessController::run() {
	while (true) {
		string cardID = queue.pop();	// sleeps here until tNFC sends a card
		handleCard(cardID);
	}
}

void AccessController::handleCard(const string& cardID) {
	// decide, show it on the LED/lock and start the timer to reset the door
	AccessResult result = validator.validate(cardID, time(NULL));
	door.apply(result);
	timer.arm();
	printResult(cardID, result);
}

void AccessController::printResult(const string& cardID, AccessResult result) {
	const char* names[] = { "GRANTED", "DENIED", "NO_RESERVATION" };	// same order as AccessResult
	printf("Card %s: %s\n", cardID.c_str(), names[result]);
	fflush(stdout);
}
