#include "device/RFIDReader.h"

#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/spi/spidev.h>

// RC522 registers
const unsigned char CommandReg    = 0x01;
const unsigned char ComIrqReg     = 0x04;
const unsigned char ErrorReg      = 0x06;
const unsigned char FIFODataReg   = 0x09;
const unsigned char FIFOLevelReg  = 0x0A;
const unsigned char BitFramingReg = 0x0D;
const unsigned char ModeReg       = 0x11;
const unsigned char TxModeReg     = 0x12;
const unsigned char RxModeReg     = 0x13;
const unsigned char TxControlReg  = 0x14;
const unsigned char TxASKReg      = 0x15;
const unsigned char TModeReg      = 0x2A;
const unsigned char TPrescalerReg = 0x2B;
const unsigned char TReloadRegH   = 0x2C;
const unsigned char TReloadRegL   = 0x2D;

// Register values
const unsigned char ADDR_READ       = 0x80;     // bit 7 of the address byte = read
const unsigned char CLEAR_ALL_FLAGS = 0x7F;
const unsigned char FLUSH_FIFO      = 0x80;
const unsigned char START_SEND      = 0x80;
const unsigned char CRC_ON          = 0x80;
const unsigned char ANTENNA_OFF     = 0x80;
const unsigned char ANTENNA_ON      = 0x83;
const unsigned char FORCE_100_ASK   = 0x40;
const unsigned char CRC_START_6363  = 0x3D;
const unsigned char TIMER_AUTO      = 0x80;
const unsigned char FLAG_RX_DONE    = 0x20;
const unsigned char FLAG_IDLE       = 0x10;
const unsigned char FLAG_TIMEOUT    = 0x01;
const unsigned char ANY_ERROR       = 0x1F;
const int TIMER_PRESCALER = 169;                // timer tick 25 us
const int TIMER_RELOAD    = 1000;               // 1000 ticks = 25 ms timeout

// RC522 commands
const unsigned char CMD_IDLE       = 0x00;
const unsigned char CMD_TRANSCEIVE = 0x0C;
const unsigned char CMD_SOFTRESET  = 0x0F;

// Card commands (ISO 14443-A)
const unsigned char CARD_REQA    = 0x26;        // "is there a card?"
const unsigned char REQA_BITS    = 7;           // REQA is only 7 bits long
const unsigned char CARD_SEL_CL1 = 0x93;        // select, cascade level 1
const unsigned char NVB_ANTICOLL = 0x20;        // "tell me your UID"
const unsigned char NVB_SELECT   = 0x70;        // "you are selected"
const unsigned char CARD_HLTA    = 0x50;        // "go to sleep"
const unsigned char CASCADE_TAG  = 0x88;        // first byte of 7-byte UIDs (not supported)


RFIDReader::RFIDReader(const string& path)
{
    unsigned char mode = SPI_MODE_0;

    fd = open(path.c_str(), O_RDWR);
    if (fd < 0 || ioctl(fd, SPI_IOC_WR_MODE, &mode) < 0) {
        perror("RFIDReader: cannot open SPI device");
    } else {
        writeReg(CommandReg, CMD_SOFTRESET);
        usleep(50000);                          // 50 ms for the chip to restart

        writeReg(TModeReg, TIMER_AUTO);
        writeReg(TPrescalerReg, TIMER_PRESCALER);
        writeReg(TReloadRegH, TIMER_RELOAD >> 8);
        writeReg(TReloadRegL, TIMER_RELOAD & 0xFF);

        writeReg(TxASKReg, FORCE_100_ASK);
        writeReg(ModeReg, CRC_START_6363);
        writeReg(TxControlReg, ANTENNA_ON);
    }
}

RFIDReader::~RFIDReader()
{
    if (fd >= 0) {
        writeReg(TxControlReg, ANTENNA_OFF);
        close(fd);
    }
}

bool RFIDReader::isReady()
{
    return fd >= 0;
}

// One 2-byte SPI transfer: sends [address][value], the answer is the second byte received
unsigned char RFIDReader::transfer(unsigned char address, unsigned char value)
{
    unsigned char tx[2] = {address, value};
    unsigned char rx[2] = {0, 0};
    struct spi_ioc_transfer tr;

    memset(&tr, 0, sizeof(tr));
    tr.tx_buf = (unsigned long)tx;
    tr.rx_buf = (unsigned long)rx;
    tr.len = 2;
    tr.speed_hz = 1000000;                      // 1 MHz
    tr.bits_per_word = 8;
    ioctl(fd, SPI_IOC_MESSAGE(1), &tr);
    return rx[1];
}

unsigned char RFIDReader::readReg(unsigned char reg)
{
    return transfer((reg << 1) | ADDR_READ, 0x00);
}

void RFIDReader::writeReg(unsigned char reg, unsigned char value)
{
    transfer(reg << 1, value);
}

// Sends bytes to the card and waits for its answer. Returns bytes received, -1 on error.
int RFIDReader::transceive(unsigned char* send, int sendLen, unsigned char* back, int backMax, unsigned char lastBits)
{
    int received = -1;
    unsigned char flags = 0;
    int loops = 0;

    writeReg(CommandReg, CMD_IDLE);
    writeReg(ComIrqReg, CLEAR_ALL_FLAGS);
    writeReg(FIFOLevelReg, FLUSH_FIFO);
    for (int i = 0; i < sendLen; i++) {
        writeReg(FIFODataReg, send[i]);
    }
    writeReg(BitFramingReg, lastBits);
    writeReg(CommandReg, CMD_TRANSCEIVE);
    writeReg(BitFramingReg, START_SEND | lastBits);

    // wait for the answer or the 25 ms timeout (loops < 2000 avoids a hang if the chip is unplugged)
    do {
        flags = readReg(ComIrqReg);
        loops++;
    } while (!(flags & (FLAG_RX_DONE | FLAG_IDLE | FLAG_TIMEOUT)) && loops < 2000);

    if ((flags & (FLAG_RX_DONE | FLAG_IDLE)) && !(readReg(ErrorReg) & ANY_ERROR)) {
        received = readReg(FIFOLevelReg);
        if (received > backMax) {
            received = backMax;
        }
        for (int i = 0; i < received; i++) {
            back[i] = readReg(FIFODataReg);
        }
    }
    return received;
}

// cardID is the UID in hex, e.g. "A1B2C3D4"
bool RFIDReader::readCard(string& cardID)
{
    unsigned char cmd[7];
    unsigned char uid[5];
    unsigned char sak[1];
    bool ok = false;

    // 1. REQA: is there a card? (answer: 2 bytes)
    cmd[0] = CARD_REQA;
    ok = fd >= 0 && transceive(cmd, 1, uid, 2, REQA_BITS) == 2;

    // 2. Anticollision: card sends UID (4 bytes) + BCC (XOR of the 4 bytes)
    if (ok) {
        cmd[0] = CARD_SEL_CL1;
        cmd[1] = NVB_ANTICOLL;
        ok = transceive(cmd, 2, uid, 5, 0) == 5 &&
             (uid[0] ^ uid[1] ^ uid[2] ^ uid[3]) == uid[4] &&
             uid[0] != CASCADE_TAG;
    }

    // 3. SELECT + HALT (with CRC): the card sleeps until it leaves, so it is read only once
    if (ok) {
        writeReg(TxModeReg, CRC_ON);
        writeReg(RxModeReg, CRC_ON);

        cmd[0] = CARD_SEL_CL1;
        cmd[1] = NVB_SELECT;
        for (int i = 0; i < 5; i++) {
            cmd[2 + i] = uid[i];
        }
        ok = transceive(cmd, 7, sak, 1, 0) == 1;

        cmd[0] = CARD_HLTA;
        cmd[1] = 0x00;
        transceive(cmd, 2, sak, 1, 0);          // the card does not answer HALT

        writeReg(TxModeReg, 0x00);              // CRC off again
        writeReg(RxModeReg, 0x00);
    }

    if (ok) {
        char hex[9];
        snprintf(hex, sizeof(hex), "%02X%02X%02X%02X", uid[0], uid[1], uid[2], uid[3]);
        cardID = hex;
    }
    return ok;
}
