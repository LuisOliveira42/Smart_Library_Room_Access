#include "access/DoorTimer.h"

#include <csignal>
#include <sys/time.h>

DoorTimer::DoorTimer(Door& door, int seconds) : door(door), seconds(seconds)
{
}

void DoorTimer::run()
{
    sigset_t set;
    int signalNumber;

    sigemptyset(&set);
    sigaddset(&set, SIGALRM);

    while (true) {
        sigwait(&set, &signalNumber);   // sleeps here until SIGALRM
        door.reset();
    }
}

void DoorTimer::arm()
{
    struct itimerval timer = {};        // it_interval = 0: fires only once
    timer.it_value.tv_sec = seconds;
    setitimer(ITIMER_REAL, &timer, NULL);
}
