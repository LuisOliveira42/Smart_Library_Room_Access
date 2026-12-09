#include "device/ElectricLock.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>

ElectricLock::ElectricLock(const std::string& path) : fd(-1)
{
    open(path);
}

ElectricLock::~ElectricLock()
{
    if (fd >= 0) {
        lock();                     // never leave the door unlocked
        ::close(fd);
    }
}

/* "::open" is needed because this member function hides the global open(). */
bool ElectricLock::open(const std::string& path)
{
    fd = ::open(path.c_str(), O_WRONLY);
    if (fd < 0) {
        std::fprintf(stderr, "ElectricLock: cannot open %s: %s\n", path.c_str(), std::strerror(errno));
    }
    return fd >= 0;
}

bool ElectricLock::isReady() const
{
    return fd >= 0;
}

void ElectricLock::unlock()
{
    writeValue('1');
}

void ElectricLock::lock()
{
    writeValue('0');
}

void ElectricLock::writeValue(char value)
{
    if (fd >= 0) {
        if (::write(fd, &value, 1) != 1) {
            std::fprintf(stderr, "ElectricLock: write failed: %s\n", std::strerror(errno));
        }
    }
}
