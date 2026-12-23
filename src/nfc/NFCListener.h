#pragma once
#include "access/CardQueue.h"
#include "device/RFIDReader.h"
using namespace std;

// Body of tNFC: every 100 ms asks the RC522 for a card and sends it to the CardQueue.
class NFCListener {
private:
	RFIDReader reader;		// RC522 reader on SPI
	CardQueue& queue;		// where the cards are sent (to tAccess)

public:
	NFCListener(CardQueue& queue, const string& device);
	bool isReady();			// true if the reader was opened
	void run();				// thread loop, never returns
};
