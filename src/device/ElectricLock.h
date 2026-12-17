#ifndef DEVICE_ELECTRICLOCK_H
#define DEVICE_ELECTRICLOCK_H

// Electric lock through the /dev/lock driver: '1' = unlocked, '0' = locked.

#include <string>
#include "common/Types.h"

class ElectricLock {
public:
    ElectricLock(const string& path);
    ~ElectricLock();

    bool isReady();
    void unlock();
    void lock();

private:
    int fd;
};

#endif
