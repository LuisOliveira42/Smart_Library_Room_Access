#ifndef DEVICE_RGBLED_H
#define DEVICE_RGBLED_H

// RGB LED through the /dev/rgbled driver: '0' off, '1' red, '2' green, '3' blue.

#include <string>
#include "common/Types.h"

class RGBLed {
public:
    RGBLed(const string& path);
    ~RGBLed();

    bool isReady();
    void changeColor(Color c);

private:
    int fd;
};

#endif
