#ifndef DEVICE_RFIDREADER_H
#define DEVICE_RFIDREADER_H

#include <string>

/* Reads the UID of MIFARE cards (4-byte UID) with the RC522 module,
 * through the generic Linux SPI driver (/dev/spidev0.0).
 * Each card is reported only once, until it leaves the reader. */
class RFIDReader {
public:
    RFIDReader(const std::string& path);    // opens the SPI device and starts the RC522
    ~RFIDReader();                          // antenna off + closes the device

    RFIDReader(const RFIDReader&) = delete;
    RFIDReader& operator=(const RFIDReader&) = delete;

    bool isReady() const;
    unsigned char chipVersion();            // 0x91 or 0x92 on an original RC522
    bool readCard(std::string& cardID);     // true when a new card is in front of the reader

private:
    int fd;

    unsigned char transfer(unsigned char address, unsigned char value);
    void writeReg(unsigned char reg, unsigned char value);
    unsigned char readReg(unsigned char reg);
    int transceive(const unsigned char* send, int sendLen,
                   unsigned char* back, int backMax, unsigned char lastBits);
};

#endif
