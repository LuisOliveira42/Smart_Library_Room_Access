// Test for ReservationManager. Usage: sqlite3 test.db < database/schema.sql ; ./test_reservation test.db
#include <cstdio>
#include "database/DatabaseEngine.h"
#include "reservation/ReservationManager.h"

int failures = 0;	// number of failed checks

// prints PASS/FAIL for one check and counts the failures
void check(const char* name, bool ok) {
	printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
	if (!ok) {
		failures++;
	}
}

// builds a reservation for a student and an hour
Reservation makeReservation(int studentNumber, time_t begin) {
	Reservation r;
	r.studentNumber = studentNumber;
	r.begin = begin;
	return r;
}

int main(int argc, char* argv[]) {
	// 1. open the test database (path from the command line)
	DatabaseEngine db(argc > 1 ? argv[1] : "test.db");
	if (!db.isReady()) {
		return 1;
	}
	ReservationManager manager(db);
	time_t slot = (time(NULL) / SLOT_SECONDS + 2) * SLOT_SECONDS;	// full hour, in the future
	time_t now = time(NULL);
	time_t currentHour = now - now % SLOT_SECONDS;	// start of the hour we are in

	// 2. create: valid hour, taken hour, half hour, current hour, past hour, unknown student
	check("create -> OK", manager.create(makeReservation(1111, slot)) == DB_OK);
	check("same hour by other student -> OVERLAP", manager.create(makeReservation(2222, slot)) == DB_OVERLAP);
	check("half hour -> INVALID_SLOT", manager.create(makeReservation(1111, slot + 1800)) == DB_INVALID_SLOT);
	check("current hour -> OK", manager.create(makeReservation(1111, currentHour)) == DB_OK);
	check("cancel current hour -> OK", manager.cancel(makeReservation(1111, currentHour)) == DB_OK);
	check("past hour -> INVALID_SLOT", manager.create(makeReservation(1111, slot - 3 * SLOT_SECONDS)) == DB_INVALID_SLOT);
	check("unknown student -> NOT_FOUND", manager.create(makeReservation(9999, slot + SLOT_SECONDS)) == DB_NOT_FOUND);

	// 3. cancel: only the owner can cancel
	check("cancel other student's -> NOT_FOUND", manager.cancel(makeReservation(2222, slot)) == DB_NOT_FOUND);
	check("cancel own -> OK", manager.cancel(makeReservation(1111, slot)) == DB_OK);

	printf(failures == 0 ? "ALL PASSED\n" : "SOME FAILED\n");
	return failures;
}
