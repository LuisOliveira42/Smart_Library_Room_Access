#include "access/AccessController.h"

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
            timer.arm();
        }
    }
}
