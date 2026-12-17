#include "access/AccessValidator.h"

AccessValidator::AccessValidator(DatabaseEngine& db) : db(db)
{
}

AccessResult AccessValidator::validate(const string& cardID, time_t now)
{
    User student;
    User owner;
    time_t slot = now - (now % SLOT_SECONDS);   // 17:42 -> 17:00

    if (db.findUser(cardID, student) != DB_OK) {
        return ACCESS_DENIED;                   // unknown card
    }

    DbResult found = db.findRoomOwner(slot, owner);
    if (found == DB_NOT_FOUND) {
        return ACCESS_NO_RESERVATION;
    }
    if (found != DB_OK || owner.studentNumber != student.studentNumber) {
        return ACCESS_DENIED;                   // someone else's reservation
    }

    AccessRecord record;
    record.studentNumber = student.studentNumber;
    record.accessTime = now;
    db.saveAccessRecord(record);
    return ACCESS_GRANTED;
}
