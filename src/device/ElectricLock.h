#ifndef DEVICE_ELECTRICLOCK_H
#define DEVICE_ELECTRICLOCK_H

#include <string>

/* Controls the electric lock through the /dev/lock driver (lock.ko).
 * The driver takes one character: '1' = unlocked, '0' = locked. */
class ElectricLock {
public:
    ElectricLock(const std::string& path);            // opens the device
    ~ElectricLock();                                  // locks + closes the device

    ElectricLock(const ElectricLock&) = delete;
    ElectricLock& operator=(const ElectricLock&) = delete;

    bool isReady() const;
    void unlock();
    void lock();

private:
    int fd;
    bool open(const std::string& path);
    void writeValue(char value);                      // writes '0' or '1' to the driver
};

#endif // DEVICE_ELECTRICLOCK_H
