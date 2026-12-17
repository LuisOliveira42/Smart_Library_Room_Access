#ifndef NFC_NFCLISTENER_H
#define NFC_NFCLISTENER_H

// Body of tNFC: every 100 ms asks the RC522 for a card and sends it to the CardQueue.

#include "access/CardQueue.h"
#include "device/RFIDReader.h"

class NFCListener {
public:
    NFCListener(CardQueue& queue, const string& device);

    bool isReady();
    void run();                 // never returns

private:
    RFIDReader reader;
    CardQueue& queue;
};

#endif
