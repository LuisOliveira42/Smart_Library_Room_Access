#include "device/Door.h"

Door::Door(const string& ledPath, const string& lockPath) :led(ledPath), lock(lockPath) {
	pthread_mutex_init(&hwMutex, NULL);		// mutex that protects the LED and the lock
}

Door::~Door() {
	pthread_mutex_destroy(&hwMutex);
}

bool Door::isReady() {
	return led.isReady() && lock.isReady();
}

void Door::apply(AccessResult r) {
	pthread_mutex_lock(&hwMutex);			// start of critical section
	// choose the LED colour and the lock state for this result
	switch (r) {
	case ACCESS_GRANTED:					// green + door open
		led.changeColor(COLOR_GREEN);
		lock.unlock();
		break;
	case ACCESS_NO_RESERVATION:				// blue + door closed
		led.changeColor(COLOR_BLUE);
		lock.lock();
		break;
	case ACCESS_DENIED:						// red + door closed
		led.changeColor(COLOR_RED);
		lock.lock();
		break;
	}
	pthread_mutex_unlock(&hwMutex);			// end of critical section
}

void Door::reset() {
	pthread_mutex_lock(&hwMutex);			// start of critical section
	led.changeColor(COLOR_OFF);
	lock.lock();
	pthread_mutex_unlock(&hwMutex);			// end of critical section
}
