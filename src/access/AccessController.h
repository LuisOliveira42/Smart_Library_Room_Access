#ifndef ACCESS_ACCESSCONTROLLER_H
#define ACCESS_ACCESSCONTROLLER_H

// Body of tAccess: pop card -> validate -> door.apply -> timer.arm -> repeat.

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
    CardQueue& queue;
    AccessValidator validator;
    Door& door;
    DoorTimer& timer;
};

#endif
