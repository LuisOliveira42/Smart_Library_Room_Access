#pragma once
#include <ctime>
#include <string>
using namespace std;

// Common types shared by every module (database, access, server).

// One row of the "users" table: a student and the card he/she uses.
struct User {
	int studentNumber = 0;		// student number (primary key)
	string cardID;				// card UID in hex, e.g. "A1B2C3D4"
};

// One row of the "reservations" table. A reservation lasts one full hour.
struct Reservation {
	int studentNumber = 0;		// student that made the reservation
	time_t begin = 0;			// Unix time, always a multiple of 3600
};

// One row of the "access_records" table (only granted entries are saved).
struct AccessRecord {
	int studentNumber = 0;		// student that entered the room
	time_t accessTime = 0;		// Unix time of the entry
};

// Result of every DatabaseEngine / ReservationManager operation.
enum DbResult {
	DB_OK,				// operation done
	DB_NOT_FOUND,		// the row does not exist
	DB_OVERLAP,			// the hour is already reserved
	DB_INVALID_SLOT,	// not a full hour, or the hour has already ended
	DB_ERROR			// sqlite error
};

// Colors of the RGB LED: '0' + value is the character written to /dev/rgbled.
enum Color {
	COLOR_OFF   = 0,
	COLOR_RED   = 1,
	COLOR_GREEN = 2,
	COLOR_BLUE  = 3
};

// Decision taken when a card is read at the door.
enum AccessResult {
	ACCESS_GRANTED,			// green LED, door unlocks
	ACCESS_DENIED,			// red LED, door stays locked
	ACCESS_NO_RESERVATION	// blue LED, door stays locked
};

// One reservation slot = 1 hour, in seconds.
const time_t SLOT_SECONDS = 3600;
