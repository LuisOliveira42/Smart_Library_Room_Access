#ifndef ACCESS_ACCESSCONTROLLER_H
#define ACCESS_ACCESSCONTROLLER_H

/*
 * Package: Access
 * Body of tAccess ("tAccess flowchart"):
 *   pop card -> validate -> door.apply(result) -> timer.arm() -> repeat
 */

#include "access/AccessValidator.h"
#include "access/CardQueue.h"
#include "access/DoorTimer.h"
#include "database/DatabaseEngine.h"
#include "device/Door.h"

class AccessController {
public:
    AccessController(CardQueue& queue, DatabaseEngine& db, Door& door, DoorTimer& timer);

    void run();                 // never returns

private:

    void log(const std::string& cardID, AccessResult result);   // prints the card and the result
    CardQueue& queue;
    AccessValidator validator;
    Door& door;
    DoorTimer& timer;
};

#endif // ACCESS_ACCESSCONTROLLER_H
