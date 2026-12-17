#include "access/AccessController.h"

#include <cstdio>

AccessController::AccessController(CardQueue& queue, DatabaseEngine& db, Door& door, DoorTimer& timer)
    : queue(queue), validator(db), door(door), timer(timer)
{
}

void AccessController::run()
{
    const char* names[] = { "GRANTED", "DENIED", "NO_RESERVATION" };   // same order as AccessResult

    while (true) {
        string cardID = queue.pop();        // sleeps here until a card arrives
        AccessResult result = validator.validate(cardID, time(NULL));
        door.apply(result);
        timer.arm();

        printf("Card %s: %s\n", cardID.c_str(), names[result]);
        fflush(stdout);
    }
}
