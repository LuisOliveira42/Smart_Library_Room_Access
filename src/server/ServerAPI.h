#pragma once
#include <string>
#include "mongoose.h"
#include "common/Types.h"
#include "database/DatabaseEngine.h"
#include "reservation/ReservationManager.h"
using namespace std;

// HTTP server of the web app (thread tServer), made with Mongoose.
// GET / -> files in /var/www, POST /reservation -> create, DELETE /reservation -> cancel.
class ServerAPI {
private:
	struct mg_mgr mgr;				// Mongoose event manager (holds the connections)
	ReservationManager manager;		// creates and cancels reservations in the database
	int port;						// TCP port the server listens on

	static void onEvent(struct mg_connection* c, int ev, void* ev_data);			// Mongoose callback (C style, so static)
	void handleRequest(struct mg_connection* c, struct mg_http_message* hm);	// sends the request to the right function
	void handleReservation(struct mg_connection* c, struct mg_http_message* hm);	// POST creates, DELETE cancels
	void serveWebPage(struct mg_connection* c, struct mg_http_message* hm);		// sends the files in /var/www
	Reservation readReservation(struct mg_http_message* hm);					// reads the JSON body
	void sendResult(struct mg_connection* c, DbResult result);					// sends the result as JSON

public:
	ServerAPI(DatabaseEngine& db, int serverPort);
	~ServerAPI();
	void run();		// listens on the port and serves requests forever (never returns)
};
