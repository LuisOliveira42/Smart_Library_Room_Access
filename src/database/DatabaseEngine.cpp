#include <cstdio>
#include "database/DatabaseEngine.h"

DatabaseEngine::DatabaseEngine(const string& path)
{
    pthread_mutex_init(&dbMutex, NULL);

    // READWRITE without CREATE: a missing file is an error, not a new empty db
    if (sqlite3_open_v2(path.c_str(), &conn, SQLITE_OPEN_READWRITE, NULL) != SQLITE_OK) {
        printf("Cannot open database %s\n", path.c_str());
        sqlite3_close(conn);
        conn = NULL;
    } else {
        sqlite3_exec(conn, "PRAGMA foreign_keys = ON;", NULL, NULL, NULL);
    }
}

DatabaseEngine::~DatabaseEngine()
{
    sqlite3_close(conn);
    pthread_mutex_destroy(&dbMutex);
}

bool DatabaseEngine::isReady()
{
    return conn != NULL;
}

DbResult DatabaseEngine::findUser(const string& cardID, User& user)
{
    DbResult result = DB_NOT_FOUND;
    sqlite3_stmt* stmt;

    pthread_mutex_lock(&dbMutex);
    sqlite3_prepare_v2(conn, "SELECT student_number, card_id FROM users WHERE card_id = ?;", -1, &stmt, NULL);
    sqlite3_bind_text(stmt, 1, cardID.c_str(), -1, SQLITE_TRANSIENT);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        user.studentNumber = sqlite3_column_int(stmt, 0);
        user.cardID = (const char*) sqlite3_column_text(stmt, 1);
        result = DB_OK;
    }
    sqlite3_finalize(stmt);
    pthread_mutex_unlock(&dbMutex);

    return result;
}

DbResult DatabaseEngine::findStudent(int studentNumber, User& user)
{
    DbResult result = DB_NOT_FOUND;
    sqlite3_stmt* stmt;

    pthread_mutex_lock(&dbMutex);
    sqlite3_prepare_v2(conn, "SELECT student_number, card_id FROM users WHERE student_number = ?;", -1, &stmt, NULL);
    sqlite3_bind_int(stmt, 1, studentNumber);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        user.studentNumber = sqlite3_column_int(stmt, 0);
        user.cardID = (const char*) sqlite3_column_text(stmt, 1);
        result = DB_OK;
    }
    sqlite3_finalize(stmt);
    pthread_mutex_unlock(&dbMutex);

    return result;
}

DbResult DatabaseEngine::findRoomOwner(time_t slot, User& owner)
{
    DbResult result = DB_NOT_FOUND;
    sqlite3_stmt* stmt;
    const char* sql = "SELECT users.student_number, users.card_id FROM reservations "
                      "JOIN users ON users.student_number = reservations.student_number "
                      "WHERE reservations.begin_time = ?;";

    pthread_mutex_lock(&dbMutex);
    sqlite3_prepare_v2(conn, sql, -1, &stmt, NULL);
    sqlite3_bind_int64(stmt, 1, slot);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        owner.studentNumber = sqlite3_column_int(stmt, 0);
        owner.cardID = (const char*) sqlite3_column_text(stmt, 1);
        result = DB_OK;
    }
    sqlite3_finalize(stmt);
    pthread_mutex_unlock(&dbMutex);

    return result;
}

DbResult DatabaseEngine::saveAccessRecord(const AccessRecord& rec)
{
    DbResult result = DB_ERROR;
    sqlite3_stmt* stmt;

    pthread_mutex_lock(&dbMutex);
    sqlite3_prepare_v2(conn, "INSERT INTO access_records (student_number, access_time) VALUES (?, ?);", -1, &stmt, NULL);
    sqlite3_bind_int(stmt, 1, rec.studentNumber);
    sqlite3_bind_int64(stmt, 2, rec.accessTime);
    if (sqlite3_step(stmt) == SQLITE_DONE) {
        result = DB_OK;
    }
    sqlite3_finalize(stmt);
    pthread_mutex_unlock(&dbMutex);

    return result;
}

DbResult DatabaseEngine::insertReservation(const Reservation& res)
{
    DbResult result = DB_ERROR;
    sqlite3_stmt* stmt;

    pthread_mutex_lock(&dbMutex);
    sqlite3_prepare_v2(conn, "INSERT INTO reservations (begin_time, student_number) VALUES (?, ?);", -1, &stmt, NULL);
    sqlite3_bind_int64(stmt, 1, res.begin);
    sqlite3_bind_int(stmt, 2, res.studentNumber);
    if (sqlite3_step(stmt) == SQLITE_DONE) {
        result = DB_OK;
    } else if (sqlite3_extended_errcode(conn) == SQLITE_CONSTRAINT_PRIMARYKEY) {
        result = DB_OVERLAP;    // begin_time is the primary key: hour already taken
    }
    sqlite3_finalize(stmt);
    pthread_mutex_unlock(&dbMutex);

    return result;
}

DbResult DatabaseEngine::deleteReservation(const Reservation& res)
{
    DbResult result = DB_NOT_FOUND;
    sqlite3_stmt* stmt;

    pthread_mutex_lock(&dbMutex);
    sqlite3_prepare_v2(conn, "DELETE FROM reservations WHERE begin_time = ? AND student_number = ?;", -1, &stmt, NULL);
    sqlite3_bind_int64(stmt, 1, res.begin);
    sqlite3_bind_int(stmt, 2, res.studentNumber);
    sqlite3_step(stmt);
    if (sqlite3_changes(conn) == 1) {
        result = DB_OK;
    }
    sqlite3_finalize(stmt);
    pthread_mutex_unlock(&dbMutex);

    return result;
}
