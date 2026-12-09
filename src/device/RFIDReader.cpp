#include "device/RFIDReader.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/spi/spidev.h>

/* =====================================================================
 * Where every value comes from:
 *   [DS] NXP MFRC522 datasheet, Rev. 3.9  -> the chip (registers, commands)
 *   [AN] NXP AN10834 "MIFARE ISO/IEC 14443 PICC selection" -> card commands
 * Implementation compared with the open-source Arduino MFRC522 library
 * (github.com/miguelbalboa/rfid).
 * ===================================================================== */

/* ---------- RC522 registers [DS 9.2, Table 20] ---------- */
const unsigned char CommandReg    = 0x01;   // [DS 9.3.1.2]  command the chip is running
const unsigned char ComIrqReg     = 0x04;   // [DS 9.3.1.5]  flags: "answer received", "timeout"...
const unsigned char ErrorReg      = 0x06;   // [DS 9.3.1.7]  error flags
const unsigned char FIFODataReg   = 0x09;   // [DS 9.3.1.10] door to the FIFO (64-byte mailbox)
const unsigned char FIFOLevelReg  = 0x0A;   // [DS 9.3.1.11] how many bytes are in the FIFO
const unsigned char BitFramingReg = 0x0D;   // [DS 9.3.1.14] start sending + bits of last byte
const unsigned char ModeReg       = 0x11;   // [DS 9.3.2.2]  CRC start value
const unsigned char TxModeReg     = 0x12;   // [DS 9.3.2.3]  CRC when sending on/off
const unsigned char RxModeReg     = 0x13;   // [DS 9.3.2.4]  CRC when receiving on/off
const unsigned char TxControlReg  = 0x14;   // [DS 9.3.2.5]  antenna on/off
const unsigned char TxASKReg      = 0x15;   // [DS 9.3.2.6]  modulation
const unsigned char TModeReg      = 0x2A;   // [DS 8.5]      timer
const unsigned char TPrescalerReg = 0x2B;   // [DS 8.5]      timer
const unsigned char TReloadRegH   = 0x2C;   // [DS 8.5]      timer
const unsigned char TReloadRegL   = 0x2D;   // [DS 8.5]      timer
const unsigned char VersionReg    = 0x37;   // [DS 9.3.4.8]  0x91 = v1.0, 0x92 = v2.0

/* ---------- Bits inside the registers ---------- */
const unsigned char ADDR_READ       = 0x80; // [DS 8.1.2.3] bit 7 of the address byte: 1 = read
const unsigned char CLEAR_ALL_FLAGS = 0x7F; // ComIrqReg: bit 7 = 0 clears bits 6..0
const unsigned char FLUSH_FIFO      = 0x80; // FIFOLevelReg bit 7 (FlushBuffer)
const unsigned char START_SEND      = 0x80; // BitFramingReg bit 7 (StartSend)
const unsigned char CRC_ON          = 0x80; // TxModeReg bit 7 (TxCRCEn) / RxModeReg bit 7 (RxCRCEn)
const unsigned char ANTENNA_OFF     = 0x80; // TxControlReg reset value
const unsigned char ANTENNA_ON      = 0x83; // TxControlReg + bits 0,1 (Tx1RFEn, Tx2RFEn)
const unsigned char FORCE_100_ASK   = 0x40; // TxASKReg bit 6: modulation used by MIFARE cards
const unsigned char CRC_START_6363  = 0x3D; // ModeReg: bits 1..0 = 01 -> CRC starts at 0x6363
const unsigned char TIMER_AUTO      = 0x80; // TModeReg bit 7 (TAuto): timer starts after sending

const unsigned char FLAG_RX_DONE    = 0x20; // ComIrqReg bit 5 (RxIRq): answer received
const unsigned char FLAG_IDLE       = 0x10; // ComIrqReg bit 4 (IdleIRq): command finished
const unsigned char FLAG_TIMEOUT    = 0x01; // ComIrqReg bit 0 (TimerIRq): no answer in time
const unsigned char ANY_ERROR       = 0x1F; // ErrorReg bits 4..0: overflow, collision, CRC, parity, protocol

/* Timer: 13.56 MHz / (2*169 + 1) = 40 kHz -> one tick = 25 us; 1000 ticks = 25 ms [DS 8.5] */
const int TIMER_PRESCALER = 169;
const int TIMER_RELOAD    = 1000;

/* ---------- RC522 commands [DS 10.3, Table 149] ---------- */
const unsigned char CMD_IDLE       = 0x00;
const unsigned char CMD_TRANSCEIVE = 0x0C;  // [DS 10.3.1.8]  send FIFO, then receive
const unsigned char CMD_SOFTRESET  = 0x0F;  // [DS 10.3.1.10] restart the chip

/* ---------- Card commands (ISO 14443-A) [AN] ---------- */
const unsigned char CARD_REQA      = 0x26;  // Request type A: "is there a card?"
const unsigned char REQA_BITS      = 7;     // REQA is a short frame of only 7 bits
const unsigned char CARD_SEL_CL1   = 0x93;  // Select, cascade level 1
const unsigned char NVB_ANTICOLL   = 0x20;  // with 0x93: "tell me your UID"
const unsigned char NVB_SELECT     = 0x70;  // with 0x93 + UID: "you are selected"
const unsigned char CARD_HLTA      = 0x50;  // Halt type A: "sleep"
const unsigned char CASCADE_TAG    = 0x88;  // first UID byte of 7-byte UID cards (not used)


RFIDReader::RFIDReader(const std::string& path) : fd(-1)
{
    unsigned char mode = SPI_MODE_0;          // the SPI mode the RC522 uses

    fd = ::open(path.c_str(), O_RDWR);
    if (fd < 0 || ioctl(fd, SPI_IOC_WR_MODE, &mode) < 0) {
        std::fprintf(stderr, "RFIDReader: cannot open %s: %s\n", path.c_str(), std::strerror(errno));
    } else {
        writeReg(CommandReg, CMD_SOFTRESET);
        usleep(50000);                         // 50 ms for the chip to restart

        writeReg(TModeReg, TIMER_AUTO);
        writeReg(TPrescalerReg, TIMER_PRESCALER);
        writeReg(TReloadRegH, TIMER_RELOAD >> 8);     // high byte of 1000
        writeReg(TReloadRegL, TIMER_RELOAD & 0xFF);   // low byte of 1000

        writeReg(TxASKReg, FORCE_100_ASK);
        writeReg(ModeReg, CRC_START_6363);
        writeReg(TxControlReg, ANTENNA_ON);
    }
}

RFIDReader::~RFIDReader()
{
    if (fd >= 0) {
        writeReg(TxControlReg, ANTENNA_OFF);
        ::close(fd);
    }
}

bool RFIDReader::isReady() const
{
    return fd >= 0;
}

unsigned char RFIDReader::chipVersion()
{
    return readReg(VersionReg);
}

/* ===================== Level 1: talking to the chip ===================== */

/* One SPI transfer of 2 bytes [DS 8.1.2]:
 *   sends    [address byte] [value]
 *   receives [  ignored   ] [answer]
 * Address byte [DS 8.1.2.3]: bit 7 = read/write, bits 6..1 = register, bit 0 = 0 */
unsigned char RFIDReader::transfer(unsigned char address, unsigned char value)
{
    unsigned char tx[2] = {address, value};
    unsigned char rx[2] = {0, 0};
    struct spi_ioc_transfer tr;

    std::memset(&tr, 0, sizeof(tr));
    tr.tx_buf = (unsigned long)tx;
    tr.rx_buf = (unsigned long)rx;
    tr.len = 2;
    tr.speed_hz = 1000000;                    // 1 MHz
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

/* ============ Level 2: asking the chip to talk to the card ============ */

/* Transceive command [DS 10.3.1.8]: sends the bytes, waits for the card's answer.
 * Returns how many bytes the card answered (-1 = no answer or error).
 * lastBits = bits sent from the last byte (0 = all 8). */
int RFIDReader::transceive(const unsigned char* send, int sendLen,
                           unsigned char* back, int backMax, unsigned char lastBits)
{
    int received = -1;
    unsigned char flags = 0;
    int loops = 0;

    writeReg(CommandReg, CMD_IDLE);              // 1. stop any command
    writeReg(ComIrqReg, CLEAR_ALL_FLAGS);        // 2. clear the flags
    writeReg(FIFOLevelReg, FLUSH_FIFO);          // 3. empty the FIFO
    for (int i = 0; i < sendLen; i++) {
        writeReg(FIFODataReg, send[i]);          // 4. put the bytes in the FIFO
    }
    writeReg(BitFramingReg, lastBits);
    writeReg(CommandReg, CMD_TRANSCEIVE);        // 5. choose the command
    writeReg(BitFramingReg, START_SEND | lastBits);  // 6. start sending

    // 7. wait until the answer arrives or the 25 ms timer ends
    //    (loops < 2000 only protects against a chip that does not answer at all)
    do {
        flags = readReg(ComIrqReg);
        loops++;
    } while (!(flags & (FLAG_RX_DONE | FLAG_IDLE | FLAG_TIMEOUT)) && loops < 2000);

    // 8. if there is an answer without errors, copy it from the FIFO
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

/* =================== Level 3: the card conversation [AN] =================== */

/* cardID is the UID in hex, e.g. "A1B2C3D4" */
bool RFIDReader::readCard(std::string& cardID)
{
    unsigned char cmd[7];
    unsigned char uid[5];
    unsigned char sak[1];
    bool ok = false;

    // 1. REQA: "is there a card?" -> card answers 2 bytes (ATQA)
    cmd[0] = CARD_REQA;
    ok = fd >= 0 && transceive(cmd, 1, uid, 2, REQA_BITS) == 2;

    // 2. Anticollision: card answers UID (4 bytes) + BCC (XOR of the 4 bytes)
    if (ok) {
        cmd[0] = CARD_SEL_CL1;
        cmd[1] = NVB_ANTICOLL;
        ok = transceive(cmd, 2, uid, 5, 0) == 5 &&
             (uid[0] ^ uid[1] ^ uid[2] ^ uid[3]) == uid[4] &&
             uid[0] != CASCADE_TAG;
    }

    // 3. SELECT + HALT: the card sleeps until it leaves the reader, so it is
    //    read only once. Both commands need a CRC, added/checked by the chip.
    if (ok) {
        writeReg(TxModeReg, CRC_ON);
        writeReg(RxModeReg, CRC_ON);

        cmd[0] = CARD_SEL_CL1;
        cmd[1] = NVB_SELECT;
        for (int i = 0; i < 5; i++) {
            cmd[2 + i] = uid[i];                 // UID + BCC
        }
        ok = transceive(cmd, 7, sak, 1, 0) == 1; // card answers 1 byte (SAK)

        cmd[0] = CARD_HLTA;
        cmd[1] = 0x00;
        transceive(cmd, 2, sak, 1, 0);           // the card does not answer HALT

        writeReg(TxModeReg, 0x00);               // CRC off again
        writeReg(RxModeReg, 0x00);
    }

    if (ok) {
        char hex[9];                             // 8 characters + '\0'
        std::snprintf(hex, sizeof(hex), "%02X%02X%02X%02X", uid[0], uid[1], uid[2], uid[3]);
        cardID = hex;
    }
    return ok;
}
