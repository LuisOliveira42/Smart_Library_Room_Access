#pragma once
#include <pthread.h>
#include <string>
#include "common/Types.h"
#include "device/RGBLed.h"
#include "device/ElectricLock.h"
using namespace std;

// The door = RGB LED + electric lock. apply() is called by tAccess, reset() by tDoorTimer.
class Door {
private:
	RGBLed led;				// shows the access result
	ElectricLock lock;		// opens and closes the door
	pthread_mutex_t hwMutex;	// only one thread at a time uses the hardware
public:
	Door(const string& ledPath, const string& lockPath);
	~Door();
	bool isReady();				// true when the LED and the lock drivers are open
	void apply(AccessResult r);	// shows the access result (LED colour + lock state)
	void reset();				// LED off and door locked again
};
