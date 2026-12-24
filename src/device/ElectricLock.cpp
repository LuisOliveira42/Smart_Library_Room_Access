#include "device/ElectricLock.h"
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>

ElectricLock::ElectricLock(const string& path) {
	// open the lock driver for writing
	fd = open(path.c_str(), O_WRONLY);
	if (fd < 0) {
		printf("ElectricLock: cannot open %s\n", path.c_str());
	}
}

ElectricLock::~ElectricLock() {
	// leave the door locked and close the driver
	lock();
	close(fd);
}

bool ElectricLock::isReady() {
	return fd >= 0;
}

void ElectricLock::unlock() {
	write(fd, "1", 1);		// '1' = unlocked
}

void ElectricLock::lock() {
	write(fd, "0", 1);		// '0' = locked
}
