#include "access/AccessValidator.h"

#include <cstdio>

AccessValidator::AccessValidator(DatabaseEngine& db) : db(db)
{
}

AccessResult AccessValidator::validate(const std::string& cardID, time_t now)
{
    AccessResult result = ACCESS_DENIED;     // unknown card or database error
    User student;
    User owner;
    time_t slot = now - (now % SLOT_SECONDS);  // 17:42 -> 17:00

    if (db.findUser(cardID, student) == DB_OK) {
        DbResult found = db.findRoomOwner(slot, owner);

        if (found == DB_NOT_FOUND) {
            result = ACCESS_NO_RESERVATION;
        } else if (found == DB_OK && owner.studentNumber == student.studentNumber) {
            result = ACCESS_GRANTED;

            AccessRecord record;
            record.studentNumber = student.studentNumber;
            record.accessTime = now;
            if (db.saveAccessRecord(record) != DB_OK) {
                /* the door still opens: the reservation is valid */
                std::fprintf(stderr, "AccessValidator: access record not saved\n");
            }
        }
        /* found == DB_OK with another owner, or DB_ERROR -> stays DENIED */
    }
    return result;
}
