/*
 * Smart Library Room Access - main program (runs on the Raspberry Pi as root).
 *
 *   1. block SIGALRM (before any thread, so every thread inherits the block
 *      and only sigwait() in tDoorTimer receives it)
 *   2. create the objects and check isReady() (Error Handling table:
 *      if something fails, no thread starts and the door stays locked)
 *   3. create the 4 threads with their priorities (SCHED_FIFO)
 */

#include <csignal>
#include <cstdio>
#include <cstring>
#include <pthread.h>
#include <sched.h>

#include "access/AccessController.h"
#include "access/CardQueue.h"
#include "access/DoorTimer.h"
#include "database/DatabaseEngine.h"
#include "device/Door.h"
#include "nfc/NFCListener.h"
#include "server/ServerAPI.h"

static const char* DB_PATH    = "/root/library.db";
static const char* LED_PATH   = "/dev/rgbled";
static const char* LOCK_PATH  = "/dev/lock";
static const char* SPI_PATH   = "/dev/spidev0.0";
static const int   DOOR_SECONDS = 5;
static const int   HTTP_PORT    = 80;

/* Priorities of the "Threads" table (SCHED_FIFO: higher number = more urgent) */
static const int PRIO_NFC       = 40;          // very high
static const int PRIO_ACCESS    = 30;          // high
static const int PRIO_DOORTIMER = 20;          // medium
static const int PRIO_SERVER    = 10;          // low

/* pthread_create can only call a plain function: each one gets its object
 * back from the void* argument and runs it. */
static void* tNFC(void* arg)
{
    ((NFCListener*) arg)->run();
    return nullptr;
}

static void* tAccess(void* arg)
{
    ((AccessController*) arg)->run();
    return nullptr;
}

static void* tDoorTimer(void* arg)
{
    ((DoorTimer*) arg)->run();
    return nullptr;
}

static void* tServer(void* arg)
{
    ((ServerAPI*) arg)->run();
    return nullptr;
}

/* Creates one thread with SCHED_FIFO and the given priority. */
static bool createThread(pthread_t* thread, void* (*function)(void*), void* arg, int priority)
{
    pthread_attr_t attr;
    struct sched_param param;
    int rc;

    std::memset(&param, 0, sizeof(param));
    param.sched_priority = priority;

    pthread_attr_init(&attr);
    pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);   // use these values, not main's
    pthread_attr_setschedpolicy(&attr, SCHED_FIFO);
    pthread_attr_setschedparam(&attr, &param);

    rc = pthread_create(thread, &attr, function, arg);
    if (rc != 0) {
        std::fprintf(stderr, "main: cannot create thread: %s\n", std::strerror(rc));
    }

    pthread_attr_destroy(&attr);
    return rc == 0;
}

int main()
{
    int exitCode = 1;

    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGALRM);
    pthread_sigmask(SIG_BLOCK, &set, nullptr);

    DatabaseEngine db(DB_PATH);
    Door door(LED_PATH, LOCK_PATH);
    CardQueue queue;
    NFCListener nfc(queue, SPI_PATH);
    DoorTimer timer(door, DOOR_SECONDS);
    AccessController controller(queue, db, door, timer);
    ServerAPI server(db, HTTP_PORT);

    if (db.isReady() && door.isReady() && queue.isReady() && nfc.isReady()) {
        pthread_t threadNFC;
        pthread_t threadAccess;
        pthread_t threadDoorTimer;
        pthread_t threadServer;

        if (createThread(&threadDoorTimer, tDoorTimer, &timer, PRIO_DOORTIMER) &&
            createThread(&threadAccess, tAccess, &controller, PRIO_ACCESS) &&
            createThread(&threadServer, tServer, &server, PRIO_SERVER) &&
            createThread(&threadNFC, tNFC, &nfc, PRIO_NFC)) {

            std::printf("Smart Library Room Access running\n");
            pthread_join(threadNFC, nullptr);   // the threads never end: main sleeps here
            exitCode = 0;
        }
    } else {
        std::fprintf(stderr, "main: a resource failed to open, the program stops (door locked)\n");
    }
    return exitCode;
}
