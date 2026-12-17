#ifndef DEVICE_DOOR_H
#define DEVICE_DOOR_H

// The door = RGB LED + electric lock. apply() runs in tAccess, reset() in tDoorTimer.

#include <pthread.h>
#include <string>
#include "common/Types.h"
#include "device/RGBLed.h"
#include "device/ElectricLock.h"

class Door {
public:
    Door(const string& ledPath, const string& lockPath);
    ~Door();

    bool isReady();
    void apply(AccessResult r);
    void reset();

private:
    RGBLed led;
    ElectricLock lock;
    pthread_mutex_t hwMutex;    // one thread at a time on the hardware
};

#endif
