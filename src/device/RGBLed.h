#pragma once
#include <string>
#include "common/Types.h"
using namespace std;

// RGB LED through the /dev/rgbled driver: '0' off, '1' red, '2' green, '3' blue.
class RGBLed {
private:
	int fd;							// file descriptor of /dev/rgbled
public:
	RGBLed(const string& path);
	~RGBLed();
	bool isReady();					// true when the driver was opened
	void changeColor(Color c);		// lights the LED with colour c (COLOR_OFF turns it off)
};
