#include "access/DoorTimer.h"

#include <csignal>
#include <cstring>
#include <sys/time.h>

DoorTimer::DoorTimer(Door& door, int seconds) : door(door), seconds(seconds)
{
}

void DoorTimer::run()
{
    sigset_t set;
    int signalNumber = 0;

    sigemptyset(&set);
    sigaddset(&set, SIGALRM);

    while (true) {
        sigwait(&set, &signalNumber);   // the thread sleeps here until SIGALRM
        door.reset();
    }
}

/* One-shot timer: it_value = time until SIGALRM, it_interval = 0 (no repeat).
 * Calling arm() again before it ends starts the count from the beginning,
 * so a second card keeps the door state for 5 s more. */
void DoorTimer::arm()
{
    struct itimerval timer;
    std::memset(&timer, 0, sizeof(timer));
    timer.it_value.tv_sec = seconds;

    setitimer(ITIMER_REAL, &timer, nullptr);
}
