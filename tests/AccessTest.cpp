// Test of the access part. LED and lock are normal files (fake_led, fake_lock).
// Usage: sqlite3 test.db < database/schema.sql ; ./test_access test.db
#include <cstdio>
#include <csignal>
#include <cstdlib>
#include <pthread.h>
#include <unistd.h>
#include "access/AccessController.h"
#include "access/AccessValidator.h"
#include "access/CardQueue.h"
#include "access/DoorTimer.h"
#include "database/DatabaseEngine.h"
#include "device/Door.h"

int failures = 0;	// number of failed checks

// Prints PASS/FAIL for one check and counts the failures.
void check(const char* name, bool ok) {
	printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
	if (!ok) {
		failures++;
	}
}

// Returns the last character written to a fake device file.
char lastValue(const char* path) {
	char last = '?';
	FILE* f = fopen(path, "r");
	int c;
	while ((c = fgetc(f)) != EOF) {
		last = (char) c;
	}
	fclose(f);
	return last;
}

// Same thread bodies as in main.cpp
void* accessThread(void* arg) {
	((AccessController*) arg)->run();
	return NULL;
}

void* doorTimerThread(void* arg) {
	((DoorTimer*) arg)->run();
	return NULL;
}

int main(int argc, char* argv[]) {
	// block SIGALRM, same as the real main
	sigset_t set;
	sigemptyset(&set);
	sigaddset(&set, SIGALRM);
	pthread_sigmask(SIG_BLOCK, &set, NULL);

	// open the test database
	DatabaseEngine db(argc > 1 ? argv[1] : "test.db");
	if (!db.isReady()) {
		printf("Cannot open the database\n");
		return 1;
	}

	// AccessValidator: student 1111 (card A1B2C3D4) reserves the current hour
	AccessValidator validator(db);
	time_t now = time(NULL);
	Reservation r;
	r.studentNumber = 1111;
	r.begin = now - (now % SLOT_SECONDS);
	db.insertReservation(r);

	check("unknown card -> DENIED", validator.validate("FFFFFFFF", now) == ACCESS_DENIED);
	check("owner's card -> GRANTED", validator.validate("A1B2C3D4", now) == ACCESS_GRANTED);
	check("other student's card -> DENIED", validator.validate("11223344", now) == ACCESS_DENIED);
	check("hour not reserved -> NO_RESERVATION", validator.validate("A1B2C3D4", now + 2 * SLOT_SECONDS) == ACCESS_NO_RESERVATION);
	db.deleteReservation(r);

	// tAccess + tDoorTimer with a 1 s timer and fake device files
	fclose(fopen("fake_led", "w"));
	fclose(fopen("fake_lock", "w"));
	CardQueue queue;
	Door door("fake_led", "fake_lock");
	DoorTimer timer(door, 1);
	AccessController controller(queue, db, door, timer);
	pthread_t t1, t2;
	pthread_create(&t1, NULL, doorTimerThread, &timer);
	pthread_create(&t2, NULL, accessThread, &controller);

	// unknown card: red LED, then after the timer LED off; the lock stays closed
	queue.push("FFFFFFFF");
	usleep(300000);
	check("unknown card -> LED red, locked", lastValue("fake_led") == '1' && lastValue("fake_lock") == '0');
	usleep(1000000);
	check("after timer -> LED off, locked", lastValue("fake_led") == '0' && lastValue("fake_lock") == '0');

	printf(failures == 0 ? "ALL PASSED\n" : "SOME FAILED\n");
	exit(failures == 0 ? 0 : 1);	// also ends the threads, which never return
}
