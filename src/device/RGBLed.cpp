#include "device/RGBLed.h"
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>

RGBLed::RGBLed(const string& path) {
	// open the LED driver for writing
	fd = open(path.c_str(), O_WRONLY);
	if (fd < 0) {
		printf("RGBLed: cannot open %s\n", path.c_str());
	}
}

RGBLed::~RGBLed() {
	// turn the LED off and close the driver
	changeColor(COLOR_OFF);
	close(fd);
}

bool RGBLed::isReady() {
	return fd >= 0;
}

void RGBLed::changeColor(Color c) {
	char value = '0' + c;			// COLOR_RED (1) -> '1'
	write(fd, &value, 1);			// the driver reads one character
}
