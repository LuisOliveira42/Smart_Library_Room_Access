#include "access/AccessValidator.h"

AccessValidator::AccessValidator(DatabaseEngine& db) :db(db) {}

AccessResult AccessValidator::validate(const string& cardID, time_t now) {
	User student;
	User owner;
	time_t slot = now - (now % SLOT_SECONDS);	// start of the current hour (17:42 -> 17:00)

	// 1. the card must belong to a registered student
	if (db.findUser(cardID, student) != DB_OK) {
		return ACCESS_DENIED;
	}

	// 2. the current hour must be reserved by someone
	DbResult found = db.findRoomOwner(slot, owner);
	if (found == DB_NOT_FOUND) {
		return ACCESS_NO_RESERVATION;
	}

	// 3. the reservation must be from this student (another student's reservation -> red)
	if (found != DB_OK || owner.studentNumber != student.studentNumber) {
		return ACCESS_DENIED;
	}

	// 4. access granted: save it in the access records
	//saveAccess(student.studentNumber, now);
	AccessRecord record;
	record.studentNumber = student.studentNumber;
	record.accessTime = now;
	db.saveAccessRecord(record);
	return ACCESS_GRANTED;
}

//void AccessValidator::saveAccess(int studentNumber, time_t now) {
	//AccessRecord record;
	//record.studentNumber = studentNumber;
	//record.accessTime = now;
	//db.saveAccessRecord(record);
//}
