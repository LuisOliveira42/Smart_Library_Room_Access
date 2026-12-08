/*
 * Small test program for ReservationManager (no test framework).
 * Each check prints PASS or FAIL.
 *
 * Usage:
 *   sqlite3 test.db < database/schema.sql    (database with the 2 test users)
 *   ./test_reservation test.db
 *
 * The test cancels the reservations it creates, so it can be run again
 * on the same file.
 */

#include <cstdio>
#include <ctime>
#include "common/Types.h"
#include "database/DatabaseEngine.h"
#include "reservation/ReservationManager.h"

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

Reservation makeReservation(int studentNumber, time_t begin)
{
    Reservation r;
    r.studentNumber = studentNumber;
    r.begin = begin;
    return r;
}

void testCreate(ReservationManager& manager, time_t slot)
{
    printf("\n--- create ---\n");
    time_t currentSlot = slot - 2 * SLOT_SECONDS;      // already started

    check("create(1111, future full hour) -> OK",
          manager.create(makeReservation(1111, slot)) == DB_OK);
    check("create(2222, same hour) -> OVERLAP",
          manager.create(makeReservation(2222, slot)) == DB_OVERLAP);
    check("create(1111, hh:30) -> INVALID_SLOT",
          manager.create(makeReservation(1111, slot + 1800)) == DB_INVALID_SLOT);
    check("create(1111, hour already started) -> INVALID_SLOT",
          manager.create(makeReservation(1111, currentSlot)) == DB_INVALID_SLOT);
    check("create(9999 unknown student) -> NOT_FOUND",
          manager.create(makeReservation(9999, slot + SLOT_SECONDS)) == DB_NOT_FOUND);
}

void testCancel(ReservationManager& manager, time_t slot)
{
    printf("\n--- cancel ---\n");

    check("cancel(2222, slot of 1111) -> NOT_FOUND",
          manager.cancel(makeReservation(2222, slot)) == DB_NOT_FOUND);
    check("cancel(9999 unknown student) -> NOT_FOUND",
          manager.cancel(makeReservation(9999, slot)) == DB_NOT_FOUND);
    check("cancel(1111, hh:30) -> INVALID_SLOT",
          manager.cancel(makeReservation(1111, slot + 1800)) == DB_INVALID_SLOT);
    check("cancel(1111, slot) -> OK",
          manager.cancel(makeReservation(1111, slot)) == DB_OK);
    check("cancel(1111, slot) again -> NOT_FOUND",
          manager.cancel(makeReservation(1111, slot)) == DB_NOT_FOUND);
}

int main(int argc, char* argv[])
{
    const char* dbPath = "test.db";
    int exitCode = 0;

    if (argc > 1) {
        dbPath = argv[1];
    }

    DatabaseEngine db(dbPath);
    ReservationManager manager(db);

    time_t now = time(nullptr);
    time_t slot = now - (now % SLOT_SECONDS) + 2 * SLOT_SECONDS;   // full hour, in 2 hours

    if (db.isReady()) {
        testCreate(manager, slot);
        testCancel(manager, slot);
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
