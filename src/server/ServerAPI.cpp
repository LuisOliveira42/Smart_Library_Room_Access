#include "server/ServerAPI.h"
#include <cstdio>

ServerAPI::ServerAPI(DatabaseEngine& db, int serverPort) : manager(db), port(serverPort)
{
    mg_log_set(MG_LL_ERROR);   // only print Mongoose errors
    mg_mgr_init(&mgr);
}

ServerAPI::~ServerAPI()
{
    mg_mgr_free(&mgr);
}

void ServerAPI::run()
{
    string url = "http://0.0.0.0:" + to_string(port);

    if (mg_http_listen(&mgr, url.c_str(), onEvent, this) == NULL) {
        printf("ServerAPI: cannot listen on %s\n", url.c_str());
        return;
    }
    while (true) {
        mg_mgr_poll(&mgr, 1000);   // waits for requests (max 1 s)
    }
}

// Mongoose is C and needs a static function; "this" comes back in c->fn_data.
void ServerAPI::onEvent(struct mg_connection* c, int ev, void* ev_data)
{
    if (ev == MG_EV_HTTP_MSG) {
        ServerAPI* self = (ServerAPI*) c->fn_data;
        self->handleRequest(c, (struct mg_http_message*) ev_data);
    }
}

void ServerAPI::handleRequest(struct mg_connection* c, struct mg_http_message* hm)
{
    if (mg_match(hm->uri, mg_str("/reservation"), NULL)) {
        Reservation r;
        r.studentNumber = mg_json_get_long(hm->body, "$.studentNumber", 0);
        r.begin = mg_json_get_long(hm->body, "$.begin", 0);

        if (mg_strcmp(hm->method, mg_str("POST")) == 0) {
            sendResult(c, manager.create(r));
        } else if (mg_strcmp(hm->method, mg_str("DELETE")) == 0) {
            sendResult(c, manager.cancel(r));
        } else {
            mg_http_reply(c, 405, "", "");
        }
    } else {
        struct mg_http_serve_opts opts = {};
        opts.root_dir = "/var/www";
        mg_http_serve_dir(c, hm, &opts);
    }
}

void ServerAPI::sendResult(struct mg_connection* c, DbResult result)
{
    int status = 500;
    const char* text = "ERROR";

    switch (result) {
        case DB_OK:           status = 200; text = "OK";           break;
        case DB_NOT_FOUND:    status = 404; text = "NOT_FOUND";    break;
        case DB_OVERLAP:      status = 409; text = "OVERLAP";      break;
        case DB_INVALID_SLOT: status = 400; text = "INVALID_SLOT"; break;
        default:                                                   break;
    }

    mg_http_reply(c, status, "Content-Type: application/json\r\n", "{\"result\":\"%s\"}", text);
}
