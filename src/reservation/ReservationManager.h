#ifndef RESERVATION_RESERVATIONMANAGER_H
#define RESERVATION_RESERVATIONMANAGER_H

// Reservation rules: a slot is a full hour in the future, the student must exist.

#include "common/Types.h"
#include "database/DatabaseEngine.h"

class ReservationManager {
private:
    DatabaseEngine& db;

    bool isValidSlot(time_t begin);

public:
    ReservationManager(DatabaseEngine& database);

    DbResult create(const Reservation& r);   // OK, INVALID_SLOT, NOT_FOUND or OVERLAP
    DbResult cancel(const Reservation& r);   // OK, INVALID_SLOT or NOT_FOUND
};

#endif
