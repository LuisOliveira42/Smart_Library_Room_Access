#include <cstdio>
#include "access/AccessController.h"

AccessController::AccessController(CardQueue& queue, DatabaseEngine& db, Door& door, DoorTimer& timer) :queue(queue), validator(db), door(door), timer(timer) {}

void AccessController::run() {
	const char* names[] = { "GRANTED", "DENIED", "NO_RESERVATION" };	// same order as AccessResult

	while (true) {
		// 1. wait for a card from tNFC
		string cardID = queue.pop();	// sleeps here until a card arrives

		// 2. decide, show it on the LED/lock and start the timer to reset the door
		AccessResult result = validator.validate(cardID, time(NULL));
		door.apply(result);
		timer.arm();

		// 3. show the result on the console
		printf("Card %s: %s\n", cardID.c_str(), names[result]);
		fflush(stdout);
	}
}
