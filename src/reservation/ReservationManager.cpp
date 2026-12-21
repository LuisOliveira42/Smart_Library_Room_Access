#include "reservation/ReservationManager.h"

ReservationManager::ReservationManager(DatabaseEngine& database) :db(database) {}

DbResult ReservationManager::create(const Reservation& r) {
	User student;

	// 1. the hour must be valid
	if (!isValidSlot(r.begin)) {
		return DB_INVALID_SLOT;
	}
	// 2. the student must exist
	if (db.findStudent(r.studentNumber, student) != DB_OK) {
		return DB_NOT_FOUND;
	}
	// 3. save it (OVERLAP if someone already has this hour)
	return db.insertReservation(r);
}

DbResult ReservationManager::cancel(const Reservation& r) {
	// the hour must be valid (past reservations cannot be cancelled)
	if (!isValidSlot(r.begin)) {
		return DB_INVALID_SLOT;
	}
	return db.deleteReservation(r);	// NOT_FOUND if the slot is not this student's
}

// Full hour (17:00, not 17:30) that has not ended yet (the current hour is allowed)
bool ReservationManager::isValidSlot(time_t begin) {
	return begin % SLOT_SECONDS == 0 && begin + SLOT_SECONDS > time(NULL);
}
