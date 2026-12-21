#include "device/ElectricLock.h"
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>

ElectricLock::ElectricLock(const string& path) {
	// open the lock driver for writing
	fd = open(path.c_str(), O_WRONLY);
	if (fd < 0) {
		perror("ElectricLock: cannot open device");
	}
}

ElectricLock::~ElectricLock() {
	// leave the door locked and close the driver
	if (fd >= 0) {
		lock();
		close(fd);
	}
}

bool ElectricLock::isReady() {
	return fd >= 0;
}

void ElectricLock::unlock() {
	if (write(fd, "1", 1) != 1) {		// '1' = unlocked
		perror("ElectricLock: write");
	}
}

void ElectricLock::lock() {
	if (write(fd, "0", 1) != 1) {		// '0' = locked
		perror("ElectricLock: write");
	}
}
