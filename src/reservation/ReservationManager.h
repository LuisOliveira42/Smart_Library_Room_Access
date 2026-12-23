#pragma once
#include <ctime>
#include "common/Types.h"
#include "database/DatabaseEngine.h"

// Reservation rules (used by the server thread): a slot is a full hour that has not ended and the student must exist
class ReservationManager {
private:
	DatabaseEngine& db;				// database shared with the other threads

	bool isValidSlot(time_t begin);	// true if begin is a full hour that has not ended yet

public:
	ReservationManager(DatabaseEngine& database);

	DbResult create(const Reservation& r);	// OK, INVALID_SLOT, NOT_FOUND or OVERLAP
	DbResult cancel(const Reservation& r);	// OK, INVALID_SLOT or NOT_FOUND
};
