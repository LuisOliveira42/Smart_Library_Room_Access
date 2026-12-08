#ifndef RESERVATION_RESERVATIONMANAGER_H
#define RESERVATION_RESERVATIONMANAGER_H

/*
 * Package: ReservationService
 * Business rules of the reservations ("Create and Cancel" flowcharts).
 *   create: valid slot? -> student exists? -> insert (slot taken -> DB_OVERLAP)
 *   cancel: valid slot? -> student exists? -> delete (not his -> DB_NOT_FOUND)
 * A valid slot is a full hour (begin % 3600 == 0) that has not started yet.
 * Used only by tServer (ServerAPI); DatabaseEngine has its own mutex.
 */

#include <ctime>
#include "common/Types.h"
#include "database/DatabaseEngine.h"

class ReservationManager {
public:
    ReservationManager(DatabaseEngine& db);

    DbResult create(const Reservation& r);
    DbResult cancel(const Reservation& r);

private:
    DatabaseEngine& db;

    bool isValidSlot(time_t begin) const;
};

#endif // RESERVATION_RESERVATIONMANAGER_H
