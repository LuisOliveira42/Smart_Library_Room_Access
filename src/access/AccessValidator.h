#ifndef ACCESS_ACCESSVALIDATOR_H
#define ACCESS_ACCESSVALIDATOR_H

// Decides if a card can open the door now: user found -> slot reserved -> owner is this student.

#include "common/Types.h"
#include "database/DatabaseEngine.h"

class AccessValidator {
public:
    AccessValidator(DatabaseEngine& db);

    AccessResult validate(const string& cardID, time_t now);

private:
    DatabaseEngine& db;
};

#endif
