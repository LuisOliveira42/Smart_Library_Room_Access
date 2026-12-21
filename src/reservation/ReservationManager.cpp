#include "reservation/ReservationManager.h"

ReservationManager::ReservationManager(DatabaseEngine& database) : db(database)
{
}

DbResult ReservationManager::create(const Reservation& r)
{
    User student;

    if (!isValidSlot(r.begin)) {
        return DB_INVALID_SLOT;
    }
    if (db.findStudent(r.studentNumber, student) != DB_OK) {
        return DB_NOT_FOUND;
    }
    return db.insertReservation(r);
}

DbResult ReservationManager::cancel(const Reservation& r)
{
    if (!isValidSlot(r.begin)) {
        return DB_INVALID_SLOT;
    }
    return db.deleteReservation(r);   // NOT_FOUND if the slot is not this student's
}

// Full hour (17:00, not 17:30) that has not ended yet (the current hour is allowed)
bool ReservationManager::isValidSlot(time_t begin)
{
    return begin % SLOT_SECONDS == 0 && begin + SLOT_SECONDS > time(NULL);
}
