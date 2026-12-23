#include <csignal>
#include <sys/time.h>
#include "access/DoorTimer.h"

DoorTimer::DoorTimer(Door& door, int seconds) :door(door), seconds(seconds) {}

void DoorTimer::run() {
	// set of signals to wait for: only SIGALRM
	sigset_t set;
	int signalNumber;
	sigemptyset(&set);
	sigaddset(&set, SIGALRM);

	// each time the timer ends: LED off and door locked
	while (true) {
		sigwait(&set, &signalNumber);	// sleeps here until SIGALRM
		door.reset();
	}
}

void DoorTimer::arm() {
	// one-shot timer: it_interval = 0, so SIGALRM comes only once after "seconds"
	struct itimerval timer = {};
	timer.it_value.tv_sec = seconds;
	setitimer(ITIMER_REAL, &timer, NULL);	// a new call replaces the old timer
}
