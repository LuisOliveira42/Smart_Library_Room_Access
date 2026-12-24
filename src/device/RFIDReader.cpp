#include "device/RFIDReader.h"
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/spi/spidev.h>

// RC522 registers (addresses)
const unsigned char CommandReg    = 0x01;	// starts and stops commands
const unsigned char ComIrqReg     = 0x04;	// interrupt flags (rx done, idle, timeout)
const unsigned char ErrorReg      = 0x06;	// error flags of the last command
const unsigned char FIFODataReg   = 0x09;	// input/output of the 64-byte FIFO
const unsigned char FIFOLevelReg  = 0x0A;	// number of bytes in the FIFO
const unsigned char BitFramingReg = 0x0D;	// bits of the last byte + start send
const unsigned char ModeReg       = 0x11;	// general mode (CRC preset)
const unsigned char TxModeReg     = 0x12;	// transmit settings (CRC on/off)
const unsigned char RxModeReg     = 0x13;	// receive settings (CRC on/off)
const unsigned char TxControlReg  = 0x14;	// antenna driver pins
const unsigned char TxASKReg      = 0x15;	// modulation settings
const unsigned char TModeReg      = 0x2A;	// internal timer mode
const unsigned char TPrescalerReg = 0x2B;	// internal timer prescaler
const unsigned char TReloadRegH   = 0x2C;	// timer reload value, high byte
const unsigned char TReloadRegL   = 0x2D;	// timer reload value, low byte

// Register values
const unsigned char ADDR_READ       = 0x80;		// bit 7 of the address byte = read
const unsigned char CLEAR_ALL_FLAGS = 0x7F;		// clears every interrupt flag
const unsigned char FLUSH_FIFO      = 0x80;		// empties the FIFO
const unsigned char START_SEND      = 0x80;		// starts the transmission
const unsigned char CRC_ON          = 0x80;		// chip adds/checks the CRC
const unsigned char ANTENNA_OFF     = 0x80;		// antenna pins off
const unsigned char ANTENNA_ON      = 0x83;		// antenna pins on
const unsigned char FORCE_100_ASK   = 0x40;		// modulation needed by the cards
const unsigned char CRC_START_6363  = 0x3D;		// CRC preset used by ISO 14443-A
const unsigned char TIMER_AUTO      = 0x80;		// timer starts after each send
const unsigned char FLAG_RX_DONE    = 0x20;		// answer received
const unsigned char FLAG_IDLE       = 0x10;		// command finished
const unsigned char FLAG_TIMEOUT    = 0x01;		// timer ran out (no answer)
const unsigned char ANY_ERROR       = 0x1F;		// mask of the error bits
const int TIMER_PRESCALER = 169;				// timer tick 25 us
const int TIMER_RELOAD    = 1000;				// 1000 ticks = 25 ms timeout

// RC522 commands
const unsigned char CMD_IDLE       = 0x00;		// stop the current command
const unsigned char CMD_TRANSCEIVE = 0x0C;		// send FIFO to the card and receive the answer
const unsigned char CMD_SOFTRESET  = 0x0F;		// restart the chip

// Card commands (ISO 14443-A)
const unsigned char CARD_REQA    = 0x26;		// "is there a card?"
const unsigned char REQA_BITS    = 7;			// REQA is only 7 bits long
const unsigned char CARD_SEL_CL1 = 0x93;		// select, cascade level 1
const unsigned char NVB_ANTICOLL = 0x20;		// "tell me your UID"
const unsigned char NVB_SELECT   = 0x70;		// "you are selected"
const unsigned char CARD_HLTA    = 0x50;		// "go to sleep"
const unsigned char CASCADE_TAG  = 0x88;		// first byte of 7-byte UIDs (not supported)


RFIDReader::RFIDReader(const string& path) {
	unsigned char mode = SPI_MODE_0;

	// open the SPI device and set SPI mode 0
	fd = open(path.c_str(), O_RDWR);
	if (fd < 0 || ioctl(fd, SPI_IOC_WR_MODE, &mode) < 0) {
		printf("RFIDReader: cannot open %s\n", path.c_str());
	}
	else {
		startChip();
	}
}

RFIDReader::~RFIDReader() {
	// antenna off and close the SPI device
	writeReg(TxControlReg, ANTENNA_OFF);
	close(fd);
}

bool RFIDReader::isReady() {
	return fd >= 0;
}

// Restarts the RC522 and sets it up to talk to the cards
void RFIDReader::startChip() {
	// restart the chip
	writeReg(CommandReg, CMD_SOFTRESET);
	usleep(50000);								// 50 ms for the chip to restart

	// internal timer = 25 ms timeout while waiting for a card answer
	writeReg(TModeReg, TIMER_AUTO);
	writeReg(TPrescalerReg, TIMER_PRESCALER);
	writeReg(TReloadRegH, TIMER_RELOAD >> 8);
	writeReg(TReloadRegL, TIMER_RELOAD & 0xFF);

	// modulation, CRC preset and antenna on
	writeReg(TxASKReg, FORCE_100_ASK);
	writeReg(ModeReg, CRC_START_6363);
	writeReg(TxControlReg, ANTENNA_ON);
}

// One 2-byte SPI transfer: sends [address][value], the answer is the second byte received
unsigned char RFIDReader::transfer(unsigned char address, unsigned char value) {
	unsigned char tx[2] = {address, value};
	unsigned char rx[2] = {0, 0};
	struct spi_ioc_transfer tr = {};		// all fields start at 0

	// describe the transfer and send it with ioctl
	tr.tx_buf = (unsigned long)tx;
	tr.rx_buf = (unsigned long)rx;
	tr.len = 2;
	tr.speed_hz = 1000000;						// 1 MHz
	tr.bits_per_word = 8;
	ioctl(fd, SPI_IOC_MESSAGE(1), &tr);
	return rx[1];
}

unsigned char RFIDReader::readReg(unsigned char reg) {
	return transfer((reg << 1) | ADDR_READ, 0x00);		// address in bits 6..1, bit 7 = read
}

void RFIDReader::writeReg(unsigned char reg, unsigned char value) {
	transfer(reg << 1, value);							// bit 7 = 0 means write
}

// Sends bytes to the card and waits for its answer. Returns bytes received, -1 on error.
int RFIDReader::transceive(unsigned char* send, int sendLen, unsigned char* back, int backMax, unsigned char lastBits) {
	// stop any command, clear the flags and empty the FIFO
	writeReg(CommandReg, CMD_IDLE);
	writeReg(ComIrqReg, CLEAR_ALL_FLAGS);
	writeReg(FIFOLevelReg, FLUSH_FIFO);

	// put the bytes to send in the FIFO
	for (int i = 0; i < sendLen; i++) {
		writeReg(FIFODataReg, send[i]);
	}

	// start the transceive and the transmission
	writeReg(BitFramingReg, lastBits);
	writeReg(CommandReg, CMD_TRANSCEIVE);
	writeReg(BitFramingReg, START_SEND | lastBits);

	// wait for the card and, if it answered, copy the answer from the FIFO
	if (!waitForAnswer()) {
		return -1;
	}
	return readFIFO(back, backMax);
}

// Waits for the answer or the 25 ms timeout. True if the card answered without errors.
bool RFIDReader::waitForAnswer() {
	unsigned char flags = 0;

	// read the flags until the card answers or the timer runs out (at most 2000 times, in case the chip is unplugged)
	for (int i = 0; i < 2000; i++) {
		flags = readReg(ComIrqReg);
		if (flags & (FLAG_RX_DONE | FLAG_IDLE | FLAG_TIMEOUT)) {
			break;
		}
	}

	// no answer (timeout)
	if (!(flags & (FLAG_RX_DONE | FLAG_IDLE))) {
		return false;
	}
	// answer with errors
	if (readReg(ErrorReg) & ANY_ERROR) {
		return false;
	}
	return true;
}

// Copies the card's answer from the FIFO to "back" (at most backMax bytes). Returns how many.
int RFIDReader::readFIFO(unsigned char* back, int backMax) {
	int received = readReg(FIFOLevelReg);		// bytes waiting in the FIFO
	if (received > backMax) {
		received = backMax;
	}
	for (int i = 0; i < received; i++) {
		back[i] = readReg(FIFODataReg);
	}
	return received;
}

// REQA: asks if there is a card in front of the reader (the card answers 2 bytes)
bool RFIDReader::isCardPresent() {
	unsigned char cmd[1] = {CARD_REQA};
	unsigned char answer[2];
	return transceive(cmd, 1, answer, 2, REQA_BITS) == 2;
}

// Anticollision: the card sends its UID (4 bytes) + BCC (XOR of the 4 bytes)
bool RFIDReader::readUID(unsigned char* uid) {
	unsigned char cmd[2] = {CARD_SEL_CL1, NVB_ANTICOLL};

	// the card must answer 5 bytes
	if (transceive(cmd, 2, uid, 5, 0) != 5) {
		return false;
	}
	// BCC check: the 5th byte is the XOR of the 4 UID bytes
	if ((uid[0] ^ uid[1] ^ uid[2] ^ uid[3]) != uid[4]) {
		return false;
	}
	// only 4-byte UIDs are supported
	if (uid[0] == CASCADE_TAG) {
		return false;
	}
	return true;
}

// SELECT: sends the UID + BCC, the card answers with 1 byte (SAK). Needs the CRC on.
bool RFIDReader::selectCard(unsigned char* uid) {
	unsigned char cmd[7] = {CARD_SEL_CL1, NVB_SELECT, uid[0], uid[1], uid[2], uid[3], uid[4]};
	unsigned char sak[1];
	return transceive(cmd, 7, sak, 1, 0) == 1;
}

// HALT: puts the card to sleep until it leaves the reader, so it is read only once. Needs the CRC on.
void RFIDReader::haltCard() {
	unsigned char cmd[2] = {CARD_HLTA, 0x00};
	unsigned char answer[1];
	transceive(cmd, 2, answer, 1, 0);			// the card does not answer HALT
}

// Turns the CRC on or off (SELECT and HALT need it, REQA and anticollision don't)
void RFIDReader::setCRC(bool on) {
	unsigned char value = 0x00;
	if (on) {
		value = CRC_ON;
	}
	writeReg(TxModeReg, value);
	writeReg(RxModeReg, value);
}

// Reads a card: REQA -> anticollision -> SELECT -> HALT. cardID is the UID in hex, e.g. "A1B2C3D4"
bool RFIDReader::readCard(string& cardID) {
	unsigned char uid[5];

	if (!isCardPresent() || !readUID(uid)) {
		return false;
	}

	setCRC(true);
	bool selected = selectCard(uid);
	haltCard();
	setCRC(false);

	if (!selected) {
		return false;
	}

	cardID = toHex(uid);
	return true;
}

// Turns the 4 UID bytes into a hex string, e.g. {0xA1, 0xB2, 0xC3, 0xD4} -> "A1B2C3D4"
string RFIDReader::toHex(unsigned char* uid) {
	const char digits[] = "0123456789ABCDEF";
	string hex = "";

	for (int i = 0; i < 4; i++) {
		hex += digits[uid[i] / 16];		// first hex digit of the byte
		hex += digits[uid[i] % 16];		// second hex digit of the byte
	}
	return hex;
}
