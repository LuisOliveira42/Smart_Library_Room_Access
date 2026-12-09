#ifndef ACCESS_ACCESSVALIDATOR_H
#define ACCESS_ACCESSVALIDATOR_H

/*
 * Package: Access
 * Decides if a card can open the door now ("tAccess flowchart"):
 *   user found? -> slot reserved? -> owner = this student?
 *   -> GRANTED (and the access record is saved)
 * A database error gives DENIED (fail-safe: the door stays locked).
 */

#include <ctime>
#include <string>
#include "common/Types.h"
#include "database/DatabaseEngine.h"

class AccessValidator {
public:
    AccessValidator(DatabaseEngine& db);

    AccessResult validate(const std::string& cardID, time_t now);

private:
    DatabaseEngine& db;
};

#endif // ACCESS_ACCESSVALIDATOR_H
