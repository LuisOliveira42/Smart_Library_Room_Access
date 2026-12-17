#ifndef DATABASE_DATABASEENGINE_H
#define DATABASE_DATABASEENGINE_H

// SQLite access for users, reservations and access records.

#include <pthread.h>
#include <sqlite3.h>
#include <ctime>
#include <string>
#include "common/Types.h"
using namespace std;

class DatabaseEngine {
private:
    sqlite3* conn;
    pthread_mutex_t dbMutex;    // one thread at a time inside sqlite

public:
    DatabaseEngine(const string& path);   // opens the file
    ~DatabaseEngine();                    // closes the file

    bool isReady();

    DbResult findUser(const string& cardID, User& user);
    DbResult findStudent(int studentNumber, User& user);
    DbResult findRoomOwner(time_t slot, User& owner);
    DbResult saveAccessRecord(const AccessRecord& rec);
    DbResult insertReservation(const Reservation& res);
    DbResult deleteReservation(const Reservation& res);   // only if the student owns the slot
};

#endif
