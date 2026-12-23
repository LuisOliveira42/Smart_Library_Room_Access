#pragma once
#include <string>
#include "common/Types.h"
using namespace std;

// Electric lock through the /dev/lock driver: '1' = unlocked, '0' = locked.
class ElectricLock {
private:
	int fd;					// file descriptor of /dev/lock
public:
	ElectricLock(const string& path);
	~ElectricLock();
	bool isReady();			// true when the driver was opened
	void unlock();			// opens the door
	void lock();			// closes the door
};
