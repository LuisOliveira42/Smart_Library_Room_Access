#include <unistd.h>
#include "nfc/NFCListener.h"

NFCListener::NFCListener(CardQueue& queue, const string& device) :reader(device), queue(queue) {}

bool NFCListener::isReady() {
	return reader.isReady();
}

void NFCListener::run() {
	string cardID;

	while (true) {
		// readCard() gives each card only once: the reader puts it to sleep (HALT) until it leaves
		if (reader.readCard(cardID)) {
			queue.push(cardID);		// send the card to tAccess
		}
		usleep(100000);				// 100 ms between reads (the thread sleeps)
	}
}
