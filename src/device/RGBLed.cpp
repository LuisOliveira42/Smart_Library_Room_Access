#include "device/RGBLed.h"

#include <cstdio>
#include <fcntl.h>
#include <unistd.h>

RGBLed::RGBLed(const string& path)
{
    fd = open(path.c_str(), O_WRONLY);
    if (fd < 0) {
        perror("RGBLed: cannot open device");
    }
}

RGBLed::~RGBLed()
{
    if (fd >= 0) {
        changeColor(COLOR_OFF);
        close(fd);
    }
}

bool RGBLed::isReady()
{
    return fd >= 0;
}

void RGBLed::changeColor(Color c)
{
    char value = '0' + c;       // COLOR_RED (1) -> '1'
    if (write(fd, &value, 1) != 1) perror("RGBLed: write");
}
