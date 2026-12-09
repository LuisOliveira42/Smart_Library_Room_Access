#ifndef SERVER_SERVERAPI_H
#define SERVER_SERVERAPI_H

/*
 * Package: Server
 * HTTP server of the web APP (thread tServer), made with Mongoose 7.24.
 *   GET /                -> files of the APP (/var/www/index.html)
 *   POST /reservation    -> ReservationManager::create
 *   DELETE /reservation  -> ReservationManager::cancel
 * Body of POST/DELETE: {"studentNumber": 1111, "begin": 1798477200}
 * Answer: {"result": "OK" | "NOT_FOUND" | "OVERLAP" | "INVALID_SLOT" | "ERROR"}
 */

#include "mongoose.h"
#include "common/Types.h"
#include "database/DatabaseEngine.h"
#include "reservation/ReservationManager.h"

class ServerAPI {
public:
    ServerAPI(DatabaseEngine& db, int serverPort);   // mg_mgr_init
    ~ServerAPI();                                    // mg_mgr_free

    void run();                                      // body of tServer (never returns)

private:
    struct mg_mgr mgr;
    ReservationManager manager;
    int port;

    static void onEvent(struct mg_connection* c, int ev, void* ev_data);
    void handleRequest(struct mg_connection* c, struct mg_http_message* hm);
    void sendResult(struct mg_connection* c, DbResult result);
};

#endif // SERVER_SERVERAPI_H
