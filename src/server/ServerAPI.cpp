#include "server/ServerAPI.h"

#include <iostream>
#include <string>

static const char* WEB_FOLDER = "/var/www";

ServerAPI::ServerAPI(DatabaseEngine& db, int serverPort) : manager(db), port(serverPort)
{
    mg_log_set(MG_LL_ERROR);   // Mongoose only prints errors (default prints debug lines)
    mg_mgr_init(&mgr);
}

ServerAPI::~ServerAPI()
{
    mg_mgr_free(&mgr);
}

void ServerAPI::run()
{
    std::string url = "http://0.0.0.0:" + std::to_string(port);

    // "this" is saved in the connection, so onEvent can find this object again
    if (mg_http_listen(&mgr, url.c_str(), onEvent, this) == nullptr) {
        std::cerr << "ServerAPI: cannot listen on " << url << std::endl;
    } else {
        while (true) {
            mg_mgr_poll(&mgr, 1000);   // blocks until a request arrives (max 1 s)
        }
    }
}

// Mongoose is a C library: it can only call a static function.
// We get our object back from c->fn_data and call the normal method.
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
        // Read the two numbers from the JSON body ("$.key" = field "key")
        long number = mg_json_get_long(hm->body, "$.studentNumber", -1);
        long begin  = mg_json_get_long(hm->body, "$.begin", -1);

        if (number < 0 || begin < 0) {
            mg_http_reply(c, 400, "Content-Type: application/json\r\n", "{\"result\":\"ERROR\"}");
        } else {
            Reservation r;
            r.studentNumber = number;
            r.begin = begin;

            if (mg_strcmp(hm->method, mg_str("POST")) == 0) {
                sendResult(c, manager.create(r));
            } else if (mg_strcmp(hm->method, mg_str("DELETE")) == 0) {
                sendResult(c, manager.cancel(r));
            } else {
                mg_http_reply(c, 405, "", "");
            }
        }
    } else {
        // GET / -> files of the web APP
        struct mg_http_serve_opts opts = {};
        opts.root_dir = WEB_FOLDER;
        mg_http_serve_dir(c, hm, &opts);
    }
}

void ServerAPI::sendResult(struct mg_connection* c, DbResult result)
{
    int status = 500;
    const char* text = "ERROR";

    switch (result) {
        case DB_OK:              status = 200; text = "OK";           break;
        case DB_OVERLAP:         status = 409; text = "OVERLAP";      break;
        case DB_INVALID_SLOT:    status = 400; text = "INVALID_SLOT"; break;
        case DB_NOT_FOUND:       status = 404; text = "NOT_FOUND";    break;
        default:                                                break;
    }

    mg_http_reply(c, status, "Content-Type: application/json\r\n", "{\"result\":\"%s\"}", text);
}
