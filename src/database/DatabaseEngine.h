#pragma once
#include <pthread.h>
#include <sqlite3.h>
#include <ctime>
#include <string>
#include "common/Types.h"
using namespace std;

// SQLite access to users, reservations and access records (used by tAccess and the server thread)
class DatabaseEngine {
private:
	sqlite3* conn;				// connection to the database file (NULL if it failed to open)
	pthread_mutex_t dbMutex;	// only one thread at a time inside sqlite

public:
	DatabaseEngine(const string& path);						// opens the database file and inits the mutex
	~DatabaseEngine();										// closes the database file and destroys the mutex

	bool isReady();											// true if the database was opened

	DbResult findUser(const string& cardID, User& user);	// finds the student that owns a card
	DbResult findStudent(int studentNumber, User& user);	// finds a student by number
	DbResult findRoomOwner(time_t slot, User& owner);		// finds who reserved the hour that starts at slot
	DbResult saveAccessRecord(const AccessRecord& rec);		// saves a granted entry
	DbResult insertReservation(const Reservation& res);		// OK, or OVERLAP if the hour is already taken
	DbResult deleteReservation(const Reservation& res);		// only deletes if the student owns the slot
};
