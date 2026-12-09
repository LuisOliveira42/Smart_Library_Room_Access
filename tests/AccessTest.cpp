/*
 * Small test program for the access part (no test framework).
 * Each check prints PASS or FAIL.
 *
 * Usage:
 *   sqlite3 test.db < database/schema.sql    (database with the 2 test users)
 *   ./test_access test.db
 *
 * The LED and the lock are replaced by two normal files (fake_led, fake_lock):
 * the program writes the same characters the drivers would receive.
 */

#include <cstdio>
#include <csignal>
#include <ctime>
#include <pthread.h>
#include <unistd.h>
#include "access/AccessController.h"
#include "access/AccessValidator.h"
#include "access/CardQueue.h"
#include "access/DoorTimer.h"
#include "database/DatabaseEngine.h"
#include "device/Door.h"

int failures = 0;

void check(const char* name, bool ok)
{
    if (ok) {
        printf("PASS  %s\n", name);
    } else {
        printf("FAIL  %s\n", name);
        failures++;
    }
}

/* Last character written to a fake device file ('?' if empty). */
char lastValue(const char* path)
{
    char last = '?';
    FILE* f = fopen(path, "r");

    if (f != nullptr) {
        int c = fgetc(f);
        while (c != EOF) {
            last = (char) c;
            c = fgetc(f);
        }
        fclose(f);
    }
    return last;
}

void createEmptyFile(const char* path)
{
    FILE* f = fopen(path, "w");
    if (f != nullptr) {
        fclose(f);
    }
}

/* ---------- 1. AccessValidator (Dry Run table) ---------- */
void testValidator(DatabaseEngine& db)
{
    printf("\n--- AccessValidator ---\n");
    AccessValidator validator(db);
    time_t now = time(nullptr);
    time_t slot = now - (now % SLOT_SECONDS);

    Reservation r;                      // student 1111 reserved the current hour
    r.studentNumber = 1111;
    r.begin = slot;
    db.insertReservation(r);

    check("unknown card -> DENIED",
          validator.validate("FFFFFFFF", now) == ACCESS_DENIED);
    check("card of the owner (1111) -> GRANTED",
          validator.validate("A1B2C3D4", now) == ACCESS_GRANTED);
    check("card of another student (2222) -> DENIED",
          validator.validate("11223344", now) == ACCESS_DENIED);
    check("known card, hour not reserved -> NO_RESERVATION",
          validator.validate("A1B2C3D4", now + 2 * SLOT_SECONDS) == ACCESS_NO_RESERVATION);

    db.deleteReservation(r);            // leave the database as it was
}

/* ---------- 2. CardQueue ---------- */
void testQueue()
{
    printf("\n--- CardQueue ---\n");
    CardQueue queue;

    check("queue opens", queue.isReady());
    queue.push("A1B2C3D4");
    queue.push("11223344");
    check("first pop gives the first card", queue.pop() == "A1B2C3D4");
    check("second pop gives the second card", queue.pop() == "11223344");
}

/* ---------- 3. tAccess + tDoorTimer together ---------- */
void* accessThread(void* arg)
{
    ((AccessController*) arg)->run();
    return nullptr;
}

void* doorTimerThread(void* arg)
{
    ((DoorTimer*) arg)->run();
    return nullptr;
}

void testThreads(DatabaseEngine& db)
{
    printf("\n--- tAccess + tDoorTimer (timer of 1 s) ---\n");
    createEmptyFile("fake_led");
    createEmptyFile("fake_lock");

    CardQueue queue;
    Door door("fake_led", "fake_lock");
    DoorTimer timer(door, 1);
    AccessController controller(queue, db, door, timer);
    pthread_t tAccess;
    pthread_t tDoorTimer;

    pthread_create(&tDoorTimer, nullptr, doorTimerThread, &timer);
    pthread_create(&tAccess, nullptr, accessThread, &controller);

    queue.push("FFFFFFFF");                       // unknown card
    usleep(300000);
    check("unknown card -> LED red, door locked",
          lastValue("fake_led") == '1' && lastValue("fake_lock") == '0');

    usleep(1000000);                              // timer of 1 s has ended
    check("after the timer -> LED off, door locked",
          lastValue("fake_led") == '0' && lastValue("fake_lock") == '0');

    /* the threads never end: the program finishes with exit() in main */
    pthread_detach(tAccess);
    pthread_detach(tDoorTimer);
}

int main(int argc, char* argv[])
{
    const char* dbPath = "test.db";

    if (argc > 1) {
        dbPath = argv[1];
    }

    /* Same as the real main: block SIGALRM before creating any thread. */
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGALRM);
    pthread_sigmask(SIG_BLOCK, &set, nullptr);

    DatabaseEngine db(dbPath);
    if (db.isReady()) {
        testValidator(db);
        testQueue();
        testThreads(db);
    } else {
        printf("Cannot open %s - create it with database/schema.sql\n", dbPath);
        failures++;
    }

    if (failures == 0) {
        printf("\nALL PASSED\n");
    } else {
        printf("\nSOME FAILED (%d)\n", failures);
    }
    fflush(stdout);
    _exit(failures == 0 ? 0 : 1);       // ends the program and its threads
}
