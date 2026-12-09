#ifndef ACCESS_DOORTIMER_H
#define ACCESS_DOORTIMER_H

/*
 * Package: Access
 * Turns the LED off and locks the door some seconds after a card
 * ("tDoorTimer flowchart").
 *   arm()  -> called by tAccess: starts (or restarts) the timer with setitimer
 *   run()  -> body of tDoorTimer: sleeps in sigwait until SIGALRM, then door.reset()
 * SIGALRM must be blocked in main BEFORE any pthread_create, so that every
 * thread inherits the block and only sigwait() in tDoorTimer receives it.
 */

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

#endif // ACCESS_DOORTIMER_H
