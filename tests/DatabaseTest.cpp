// Test for DatabaseEngine. Usage: sqlite3 test.db < database/schema.sql ; ./test_database test.db
#include <cstdio>
#include "database/DatabaseEngine.h"

int failures = 0;	// number of failed checks

// prints PASS/FAIL for one check and counts the failures
void check(const char* name, bool ok) {
	printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
	if (!ok) {
		failures++;
	}
}

int main(int argc, char* argv[]) {
	// 1. open the test database (path from the command line)
	DatabaseEngine db(argc > 1 ? argv[1] : "test.db");
	check("database opens", db.isReady());
	if (!db.isReady()) {
		return 1;
	}

	// 2. find users by card and by student number (test users from schema.sql)
	User u;
	check("known card -> OK", db.findUser("A1B2C3D4", u) == DB_OK && u.studentNumber == 1111);
	check("unknown card -> NOT_FOUND", db.findUser("FFFFFFFF", u) == DB_NOT_FOUND);
	check("student 2222 -> OK", db.findStudent(2222, u) == DB_OK);

	// 3. insert, find and delete a reservation
	Reservation res;
	res.studentNumber = 1111;
	res.begin = (time(NULL) / SLOT_SECONDS + 2) * SLOT_SECONDS;	// full hour, in the future
	check("insert reservation -> OK", db.insertReservation(res) == DB_OK);
	check("same hour again -> OVERLAP", db.insertReservation(res) == DB_OVERLAP);
	check("room owner -> 1111", db.findRoomOwner(res.begin, u) == DB_OK && u.studentNumber == 1111);
	check("delete reservation -> OK", db.deleteReservation(res) == DB_OK);
	check("delete again -> NOT_FOUND", db.deleteReservation(res) == DB_NOT_FOUND);

	// 4. save an access record
	AccessRecord rec;
	rec.studentNumber = 1111;
	rec.accessTime = time(NULL);
	check("save access record -> OK", db.saveAccessRecord(rec) == DB_OK);

	printf(failures == 0 ? "ALL PASSED\n" : "SOME FAILED\n");
	return failures;
}
