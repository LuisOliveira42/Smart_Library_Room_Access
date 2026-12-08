/*
 * Package: ReservationService
 * Implementation of ReservationManager (see ReservationManager.h).
 *
 * No mutex here: this class has no data of its own that changes, and
 * every DatabaseEngine method already locks dbMutex.
 */

#include "reservation/ReservationManager.h"

/* "db" is a reference, so it must be set in the initializer list. */
ReservationManager::ReservationManager(DatabaseEngine& db) : db(db)
{
}

DbResult ReservationManager::create(const Reservation& r)
{
    DbResult result = DB_INVALID_SLOT;
    User student;                       // filled by findStudent, not used after

    if (isValidSlot(r.begin)) {
        result = db.findStudent(r.studentNumber, student);       // DB_OK or DB_NOT_FOUND
        if (result == DB_OK) {
            result = db.insertReservation(r);                     // DB_OK or DB_OVERLAP
        }
    }
    return result;
}

DbResult ReservationManager::cancel(const Reservation& r)
{
    DbResult result = DB_INVALID_SLOT;
    User student;

    if (isValidSlot(r.begin)) {
        result = db.findStudent(r.studentNumber, student);
        if (result == DB_OK) {
            result = db.deleteReservation(r);                     // DB_OK or DB_NOT_FOUND
        }
    }
    return result;
}

/* Full hour (17:00, not 17:30) that has not started yet. */
bool ReservationManager::isValidSlot(time_t begin) const
{
    return (begin % SLOT_SECONDS == 0) && (begin > time(nullptr));
}
