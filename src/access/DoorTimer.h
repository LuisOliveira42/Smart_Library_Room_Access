#ifndef ACCESS_DOORTIMER_H
#define ACCESS_DOORTIMER_H

// Body of tDoorTimer: waits for SIGALRM (sigwait), then LED off and door locked.
// arm() (from tAccess) starts the timer again. main must block SIGALRM before creating threads.

#include "device/Door.h"

class DoorTimer {
public:
    DoorTimer(Door& door, int seconds);

    void run();                 // never returns
    void arm();

private:
    Door& door;
    int seconds;
};

#endif
