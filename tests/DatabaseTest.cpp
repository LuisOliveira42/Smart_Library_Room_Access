/*
 * Small test program for DatabaseEngine (no test framework).
 * Each check prints PASS or FAIL.
 *
 * Usage:
 *   sqlite3 test.db < database/schema.sql    (fresh database with the 2 test users)
 *   ./test_database test.db
 *
 * The test deletes the reservations it creates, so it can be run again
 * on the same file.
 */

#include <cstdio>
#include <ctime>
#include "common/Types.h"
#include "database/DatabaseEngine.h"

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

bool fileExists(const char* path)
{
    bool exists = false;
    FILE* f = fopen(path, "r");

    if (f != nullptr) {
        exists = true;
        fclose(f);
    }
    return exists;
}

/* ---------- 1. open ---------- */
void testOpen(const char* dbPath)
{
    printf("\n--- open / isReady ---\n");

    DatabaseEngine none("does_not_exist.db");
    check("missing file -> isReady() is false", none.isReady() == false);
    check("missing file is not created", fileExists("does_not_exist.db") == false);

    DatabaseEngine db(dbPath);
    check("existing file -> isReady() is true", db.isReady() == true);
}

/* ---------- 2. users ---------- */
void testUsers(DatabaseEngine& db)
{
    printf("\n--- findUser / findStudent ---\n");
    User u;
    DbResult r;

    r = db.findUser("A1B2C3D4", u);
    check("findUser(known card) -> OK, student 1111",
          r == DB_OK && u.studentNumber == 1111);

    r = db.findUser("FFFFFFFF", u);
    check("findUser(unknown card) -> NOT_FOUND", r == DB_NOT_FOUND);

    r = db.findStudent(2222, u);
    check("findStudent(2222) -> OK, card 11223344",
          r == DB_OK && u.cardID == "11223344");

    r = db.findStudent(9999, u);
    check("findStudent(9999) -> NOT_FOUND", r == DB_NOT_FOUND);
}

/* ---------- 3. reservations ---------- */
void testReservations(DatabaseEngine& db)
{
    printf("\n--- insertReservation / findRoomOwner / deleteReservation ---\n");

    time_t now = time(nullptr);
    time_t slot = now - (now % SLOT_SECONDS) + 2 * SLOT_SECONDS;   // full hour, in 2 hours
    User owner;
    DbResult r;

    Reservation res1111;                 // student 1111 at "slot"
    res1111.studentNumber = 1111;
    res1111.begin = slot;

    Reservation res2222;                 // student 2222 at the same "slot"
    res2222.studentNumber = 2222;
    res2222.begin = slot;

    Reservation res9999;                 // student that does not exist
    res9999.studentNumber = 9999;
    res9999.begin = slot + SLOT_SECONDS;

    r = db.insertReservation(res1111);
    check("insert(1111, slot) -> OK", r == DB_OK);

    r = db.insertReservation(res2222);
    check("insert(2222, same slot) -> OVERLAP", r == DB_OVERLAP);

    r = db.insertReservation(res9999);
    check("insert(9999 unknown student) -> ERROR (foreign key)", r == DB_ERROR);

    r = db.findRoomOwner(slot, owner);
    check("findRoomOwner(slot) -> OK, 1111 / A1B2C3D4",
          r == DB_OK && owner.studentNumber == 1111 && owner.cardID == "A1B2C3D4");

    r = db.findRoomOwner(slot + SLOT_SECONDS, owner);
    check("findRoomOwner(free slot) -> NOT_FOUND", r == DB_NOT_FOUND);

    r = db.deleteReservation(res2222);
    check("delete(2222, slot of 1111) -> NOT_FOUND", r == DB_NOT_FOUND);

    r = db.deleteReservation(res1111);
    check("delete(1111, slot) -> OK", r == DB_OK);

    r = db.deleteReservation(res1111);
    check("delete(1111, slot) again -> NOT_FOUND", r == DB_NOT_FOUND);
}

/* ---------- 4. access records ---------- */
void testAccessRecords(DatabaseEngine& db)
{
    printf("\n--- saveAccessRecord ---\n");
    DbResult r;

    AccessRecord rec;
    rec.studentNumber = 1111;
    rec.accessTime = time(nullptr);

    r = db.saveAccessRecord(rec);
    check("save(1111, now) -> OK", r == DB_OK);

    rec.studentNumber = 9999;            // student that does not exist
    r = db.saveAccessRecord(rec);
    check("save(9999 unknown student) -> ERROR (foreign key)", r == DB_ERROR);
}

int main(int argc, char* argv[])
{
    const char* dbPath = "test.db";
    int exitCode = 0;

    if (argc > 1) {
        dbPath = argv[1];
    }

    testOpen(dbPath);

    DatabaseEngine db(dbPath);
    if (db.isReady()) {
        testUsers(db);
        testReservations(db);
        testAccessRecords(db);
    } else {
        printf("Cannot open %s - create it with database/schema.sql\n", dbPath);
        failures++;
    }

    if (failures == 0) {
        printf("\nALL PASSED\n");
    } else {
        printf("\nSOME FAILED (%d)\n", failures);
        exitCode = 1;
    }
    return exitCode;
}
