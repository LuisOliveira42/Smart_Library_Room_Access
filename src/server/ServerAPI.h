#ifndef SERVER_SERVERAPI_H
#define SERVER_SERVERAPI_H

// HTTP server of the web app (thread tServer), made with Mongoose.
// GET / -> /var/www, POST /reservation -> create, DELETE /reservation -> cancel.

#include "mongoose.h"
#include "common/Types.h"
#include "database/DatabaseEngine.h"
#include "reservation/ReservationManager.h"

class ServerAPI {
public:
    ServerAPI(DatabaseEngine& db, int serverPort);
    ~ServerAPI();

    void run();   // never returns

private:
    struct mg_mgr mgr;
    ReservationManager manager;
    int port;

    static void onEvent(struct mg_connection* c, int ev, void* ev_data);
    void handleRequest(struct mg_connection* c, struct mg_http_message* hm);
    void sendResult(struct mg_connection* c, DbResult result);
};

#endif
