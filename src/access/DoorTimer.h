#pragma once
#include "device/Door.h"

// Body of tDoorTimer: waits for SIGALRM (sigwait), then turns the LED off and locks the door.
// arm() is called by tAccess. main must block SIGALRM before creating the threads.
class DoorTimer {
private:
	Door& door;			// door to reset when the time ends
	int seconds;		// how long the LED/lock stay on

public:
	DoorTimer(Door& door, int seconds);
	void run();			// thread loop, never returns
	void arm();			// starts (or restarts) the timer
};
