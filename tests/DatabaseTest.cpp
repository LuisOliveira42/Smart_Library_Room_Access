// Test for DatabaseEngine. Usage: sqlite3 test.db < database/schema.sql ; ./test_database test.db
#include <cstdio>
#include "database/DatabaseEngine.h"

int failures = 0;

void check(const char* name, bool ok)
{
    printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) failures++;
}

int main(int argc, char* argv[])
{
    DatabaseEngine db(argc > 1 ? argv[1] : "test.db");
    check("database opens", db.isReady());
    if (!db.isReady()) return 1;

    User u;
    check("known card -> OK", db.findUser("A1B2C3D4", u) == DB_OK && u.studentNumber == 1111);
    check("unknown card -> NOT_FOUND", db.findUser("FFFFFFFF", u) == DB_NOT_FOUND);
    check("student 2222 -> OK", db.findStudent(2222, u) == DB_OK);

    Reservation res;
    res.studentNumber = 1111;
    res.begin = (time(NULL) / SLOT_SECONDS + 2) * SLOT_SECONDS;   // full hour, in the future
    check("insert reservation -> OK", db.insertReservation(res) == DB_OK);
    check("same hour again -> OVERLAP", db.insertReservation(res) == DB_OVERLAP);
    check("room owner -> 1111", db.findRoomOwner(res.begin, u) == DB_OK && u.studentNumber == 1111);
    check("delete reservation -> OK", db.deleteReservation(res) == DB_OK);
    check("delete again -> NOT_FOUND", db.deleteReservation(res) == DB_NOT_FOUND);

    AccessRecord rec;
    rec.studentNumber = 1111;
    rec.accessTime = time(NULL);
    check("save access record -> OK", db.saveAccessRecord(rec) == DB_OK);

    printf(failures == 0 ? "ALL PASSED\n" : "SOME FAILED\n");
    return failures;
}
