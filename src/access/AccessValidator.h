#pragma once
#include "common/Types.h"
#include "database/DatabaseEngine.h"
using namespace std;

// Decides if a card can open the door now (used by tAccess).
class AccessValidator {
private:
	DatabaseEngine& db;		// where users, reservations and accesses are kept

public:
	AccessValidator(DatabaseEngine& db);
	AccessResult validate(const string& cardID, time_t now);	// GRANTED, DENIED or NO_RESERVATION
};
