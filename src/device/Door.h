#ifndef DEVICE_DOOR_H
#define DEVICE_DOOR_H

/*
 * Package: Device
 * The door = RGB LED + electric lock, always changed together.
 * apply() is called by tAccess and reset() by tDoorTimer (5 s later),
 * so both lock hwMutex.
 */

#include <pthread.h>
#include <string>
#include "common/Types.h"
#include "device/RGBLed.h"
#include "device/ElectricLock.h"

class Door {
public:
    Door(const std::string& ledPath, const std::string& lockPath);
    ~Door();                                // destroys hwMutex

    bool isReady() const;                   // LED and lock devices are open
    void apply(AccessResult r);             // shows the result of a card read
    void reset();                           // LED off and door locked (after 5 s)

private:
    RGBLed led;
    ElectricLock lock;
    pthread_mutex_t hwMutex;                // one thread at a time on the hardware
};

#endif // DEVICE_DOOR_H
