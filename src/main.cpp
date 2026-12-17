// Smart Library Room Access - main program (runs on the Raspberry Pi as root).

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <pthread.h>

#include "access/AccessController.h"
#include "access/CardQueue.h"
#include "access/DoorTimer.h"
#include "database/DatabaseEngine.h"
#include "device/Door.h"
#include "nfc/NFCListener.h"
#include "server/ServerAPI.h"

void* tNFC(void* arg)
{
    ((NFCListener*) arg)->run();
    return NULL;
}

void* tAccess(void* arg)
{
    ((AccessController*) arg)->run();
    return NULL;
}

void* tDoorTimer(void* arg)
{
    ((DoorTimer*) arg)->run();
    return NULL;
}

void* tServer(void* arg)
{
    ((ServerAPI*) arg)->run();
    return NULL;
}

// Creates a thread with SCHED_FIFO and the given priority (higher = more urgent).
pthread_t startThread(void* (*function)(void*), void* arg, int priority)
{
    pthread_t thread;
    pthread_attr_t attr;
    struct sched_param param;
    param.sched_priority = priority;

    pthread_attr_init(&attr);
    pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&attr, SCHED_FIFO);
    pthread_attr_setschedparam(&attr, &param);
    if (pthread_create(&thread, &attr, function, arg) != 0) {
        printf("Cannot create thread (run as root)\n");
        exit(1);
    }
    pthread_attr_destroy(&attr);
    return thread;
}

int main()
{
    // Block SIGALRM before creating threads, so only sigwait() in tDoorTimer gets it.
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGALRM);
    pthread_sigmask(SIG_BLOCK, &set, NULL);

    DatabaseEngine db("/root/library.db");
    Door door("/dev/rgbled", "/dev/lock");
    CardQueue queue;
    NFCListener nfc(queue, "/dev/spidev0.0");
    DoorTimer timer(door, 5);
    AccessController controller(queue, db, door, timer);
    ServerAPI server(db, 80);

    if (!db.isReady() || !door.isReady() || !queue.isReady() || !nfc.isReady()) {
        printf("Something failed to open, the program stops (door locked)\n");
        return 1;
    }

    pthread_t threadNFC = startThread(tNFC, &nfc, 40);
    startThread(tAccess, &controller, 30);
    startThread(tDoorTimer, &timer, 20);
    startThread(tServer, &server, 10);

    printf("Smart Library Room Access running\n");
    pthread_join(threadNFC, NULL);  // the threads never end: main sleeps here
    return 0;
}
