#pragma once
#include <string>
#include "common/Types.h"
using namespace std;

// Reads the 4-byte UID of MIFARE cards with the RC522 module over SPI (/dev/spidev0.0). Used by tNFC.
class RFIDReader {
private:
	int fd;		// file descriptor of the SPI device

	unsigned char transfer(unsigned char address, unsigned char value);		// one 2-byte SPI exchange
	void writeReg(unsigned char reg, unsigned char value);					// writes an RC522 register
	unsigned char readReg(unsigned char reg);								// reads an RC522 register
	int transceive(unsigned char* send, int sendLen, unsigned char* back, int backMax, unsigned char lastBits);	// talks to the card
public:
	RFIDReader(const string& path);
	~RFIDReader();
	bool isReady();					// true when the SPI device was opened
	bool readCard(string& cardID);	// true when a new card is in front of the reader (cardID = UID in hex)
};
