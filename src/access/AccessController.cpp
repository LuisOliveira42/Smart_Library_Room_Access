#include "access/AccessController.h"

#include <cstdio>
#include <ctime>
#include <string>

AccessController::AccessController(CardQueue& queue, DatabaseEngine& db, Door& door, DoorTimer& timer)
    : queue(queue), validator(db), door(door), timer(timer)
{
}

void AccessController::run()
{
    while (true) {
        std::string cardID = queue.pop();          // the thread sleeps here until a card arrives

        if (!cardID.empty()) {                     // empty = the receive failed
            AccessResult result = validator.validate(cardID, time(nullptr));
            door.apply(result);
            log(cardID, result);
            timer.arm();
        }
    }
}

/* One line on the console for each card, to test on the Pi and in the demo. */
void AccessController::log(const std::string& cardID, AccessResult result)
{
    const char* text = "DENIED";

    if (result == ACCESS_GRANTED) {
        text = "GRANTED";
    } else if (result == ACCESS_NO_RESERVATION) {
        text = "NO_RESERVATION";
    }
    std::printf("Card %s: %s\n", cardID.c_str(), text);
    std::fflush(stdout);
}
