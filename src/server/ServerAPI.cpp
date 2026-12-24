#include "server/ServerAPI.h"
#include <cstdio>

ServerAPI::ServerAPI(DatabaseEngine& db, int serverPort) :manager(db), port(serverPort) {
	mg_log_set(MG_LL_ERROR);	// only print Mongoose errors
	mg_mgr_init(&mgr);			// init the event manager (freed in the destructor)
}

ServerAPI::~ServerAPI() {
	mg_mgr_free(&mgr);			// close all connections and free the manager
}

void ServerAPI::run() {
	string url = "http://0.0.0.0:" + to_string(port);

	// open the listening socket; onEvent gets "this" back in c->fn_data
	if (mg_http_listen(&mgr, url.c_str(), onEvent, this) == NULL) {
		printf("ServerAPI: cannot listen on %s\n", url.c_str());
		return;
	}

	// event loop: blocks waiting for requests (max 1 s each call)
	while (true) {
		mg_mgr_poll(&mgr, 1000);
	}
}

// Mongoose is C and needs a static function, so we get the object back from c->fn_data
void ServerAPI::onEvent(struct mg_connection* c, int ev, void* ev_data) {
	if (ev == MG_EV_HTTP_MSG) {		// a full HTTP request arrived
		ServerAPI* self = (ServerAPI*) c->fn_data;
		self->handleRequest(c, (struct mg_http_message*) ev_data);
	}
}

void ServerAPI::handleRequest(struct mg_connection* c, struct mg_http_message* hm) {
	if (mg_match(hm->uri, mg_str("/reservation"), NULL)) {
		handleReservation(c, hm);
	}
	else {
		serveWebPage(c, hm);		// any other path is a file of the web page
	}
}

void ServerAPI::handleReservation(struct mg_connection* c, struct mg_http_message* hm) {
	Reservation r = readReservation(hm);

	if (mg_match(hm->method, mg_str("POST"), NULL)) {
		sendResult(c, manager.create(r));
	}
	else if (mg_match(hm->method, mg_str("DELETE"), NULL)) {
		sendResult(c, manager.cancel(r));
	}
	else {
		mg_http_reply(c, 405, "", "");		// method not allowed
	}
}

void ServerAPI::serveWebPage(struct mg_connection* c, struct mg_http_message* hm) {
	struct mg_http_serve_opts opts = {};
	opts.root_dir = "/var/www";
	mg_http_serve_dir(c, hm, &opts);
}

// Body of the request: {"studentNumber": 1111, "begin": 1798477200}
Reservation ServerAPI::readReservation(struct mg_http_message* hm) {
	Reservation r;
	r.studentNumber = mg_json_get_long(hm->body, "$.studentNumber", 0);	// 0 if missing
	r.begin = mg_json_get_long(hm->body, "$.begin", 0);					// Unix time in seconds
	return r;
}

void ServerAPI::sendResult(struct mg_connection* c, DbResult result) {
	int status = 500;
	const char* text = "ERROR";

	// convert the database result into an HTTP status and a text for the page
	switch (result) {
	case DB_OK:
		status = 200;
		text = "OK";
		break;
	case DB_NOT_FOUND:
		status = 404;
		text = "NOT_FOUND";
		break;
	case DB_OVERLAP:
		status = 409;
		text = "OVERLAP";
		break;
	case DB_INVALID_SLOT:
		status = 400;
		text = "INVALID_SLOT";
		break;
	default:
		break;
	}

	// answer like {"result":"OK"}
	mg_http_reply(c, status, "Content-Type: application/json\r\n", "{\"result\":\"%s\"}", text);
}
