#ifndef NFC_NFCLISTENER_H
#define NFC_NFCLISTENER_H

/*
 * Package: NFC
 * Body of tNFC ("tNFC flowchart"): every 100 ms asks the RC522 for a card
 * and sends new cards to the CardQueue. The same card again within 2 s is
 * ignored (debounce), so a card held on the reader gives only one entry.
 */

#include <ctime>
#include <string>
#include "access/CardQueue.h"
#include "device/RFIDReader.h"

class NFCListener {
public:
    NFCListener(CardQueue& queue, const std::string& device);

    bool isReady() const;
    void run();                                 // never returns

private:
    RFIDReader reader;
    CardQueue& queue;
    std::string lastID;                         // last card sent to the queue
    time_t lastReadTime;                        // when it was sent

    bool isRepeated(const std::string& cardID, time_t now) const;
};

#endif // NFC_NFCLISTENER_H
