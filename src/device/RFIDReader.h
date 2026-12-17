#ifndef DEVICE_RFIDREADER_H
#define DEVICE_RFIDREADER_H

// Reads the 4-byte UID of MIFARE cards with the RC522 module over SPI (/dev/spidev0.0).

#include <string>
#include "common/Types.h"

class RFIDReader {
public:
    RFIDReader(const string& path);
    ~RFIDReader();

    bool isReady();
    bool readCard(string& cardID);      // true when a new card is in front of the reader

private:
    int fd;

    unsigned char transfer(unsigned char address, unsigned char value);
    void writeReg(unsigned char reg, unsigned char value);
    unsigned char readReg(unsigned char reg);
    int transceive(unsigned char* send, int sendLen, unsigned char* back, int backMax, unsigned char lastBits);
};

#endif
