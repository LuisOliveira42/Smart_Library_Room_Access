// Hardware test - checks the board on the Raspberry Pi, one part at a time (run as root).
// ./test_hardware led | lock | reader | card
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <string>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/spi/spidev.h>
#include "device/Door.h"
#include "device/ElectricLock.h"
#include "device/RFIDReader.h"
#include "device/RGBLed.h"
using namespace std;

const string LED_PATH  = "/dev/rgbled";
const string LOCK_PATH = "/dev/lock";
const string SPI_PATH  = "/dev/spidev0.0";

// Lights one colour for 2 seconds
void showColor(RGBLed& led, Color c, const char* name) {
	printf("LED: %s\n", name);
	led.changeColor(c);
	sleep(2);
}

// Red, green, blue and off
void testLed() {
	RGBLed led(LED_PATH);
	if (!led.isReady()) {
		return;
	}
	showColor(led, COLOR_RED, "red");
	showColor(led, COLOR_GREEN, "green");
	showColor(led, COLOR_BLUE, "blue");
	showColor(led, COLOR_OFF, "off");
}

// Opens and closes the lock 3 times (the relay must click each time)
void testLock() {
	ElectricLock lock(LOCK_PATH);
	if (!lock.isReady()) {
		return;
	}
	for (int i = 1; i <= 3; i++) {
		printf("Lock %d/3: unlocked\n", i);
		lock.unlock();
		sleep(2);
		printf("Lock %d/3: locked\n", i);
		lock.lock();
		sleep(2);
	}
}

// Reads the version register of the RC522, only to check the wires (no card needed)
void testReader() {
	unsigned char tx[2] = {0xEE, 0x00};		// 0xEE = read register 0x37 (VersionReg)
	unsigned char rx[2] = {0, 0};
	struct spi_ioc_transfer tr;

	// open the SPI device
	int fd = open(SPI_PATH.c_str(), O_RDWR);
	if (fd < 0) {
		perror("Reader: cannot open SPI device");
		return;
	}

	// one 2-byte transfer: the answer is the second byte
	memset(&tr, 0, sizeof(tr));
	tr.tx_buf = (unsigned long)tx;
	tr.rx_buf = (unsigned long)rx;
	tr.len = 2;
	tr.speed_hz = 1000000;					// 1 MHz
	tr.bits_per_word = 8;
	ioctl(fd, SPI_IOC_MESSAGE(1), &tr);
	close(fd);

	// 0x00 and 0xFF mean that the chip did not answer
	printf("Reader: version 0x%02X\n", rx[1]);
	if (rx[1] == 0x00 || rx[1] == 0xFF) {
		printf("Reader: NO ANSWER, check the wires, the 3.3 V and the RST pin\n");
	}
	else {
		printf("Reader: OK\n");
	}
}

// Everything together: each card gives green + door open for 5 seconds. Stops after 3 cards.
void testCard() {
	Door door(LED_PATH, LOCK_PATH);
	RFIDReader reader(SPI_PATH);
	string cardID;
	int cards = 0;

	if (!door.isReady() || !reader.isReady()) {
		return;
	}
	printf("Put a card on the reader (3 times)\n");
	while (cards < 3) {
		if (reader.readCard(cardID)) {
			cards++;
			printf("Card %d/3: %s\n", cards, cardID.c_str());
			door.apply(ACCESS_GRANTED);		// green + door open
			sleep(5);
			door.reset();					// LED off + door locked
		}
		usleep(100000);						// 100 ms between reads
	}
}

int main(int argc, char* argv[]) {
	string test = "";
	if (argc > 1) {
		test = argv[1];
	}

	// run the test that was asked for
	if (test == "led") {
		testLed();
	}
	else if (test == "lock") {
		testLock();
	}
	else if (test == "reader") {
		testReader();
	}
	else if (test == "card") {
		testCard();
	}
	else {
		printf("Usage: ./test_hardware led | lock | reader | card\n");
	}
	return 0;
}
