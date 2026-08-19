#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

class FreeRTOSRAIILock {
private:
    SemaphoreHandle_t _mutex;
    bool _isLocked;

public:
    // Attempts to take the mutex upon construction
    FreeRTOSRAIILock(SemaphoreHandle_t mutex, TickType_t timeoutTicks) 
        : _mutex(mutex), _isLocked(false) {
        if (_mutex != nullptr) {
            _isLocked = (xSemaphoreTake(_mutex, timeoutTicks) == pdTRUE);
        }
    }

    // Automatically releases the mutex when going out of scope
    ~FreeRTOSRAIILock() {
        if (_isLocked && _mutex != nullptr) {
            xSemaphoreGive(_mutex);
        }
    }

    // Check if the lock was successfully acquired
    bool isLocked() const { return _isLocked; }

    // Prevent copying to avoid double-releasing the mutex
    FreeRTOSRAIILock(const FreeRTOSRAIILock&) = delete;
    FreeRTOSRAIILock& operator=(const FreeRTOSRAIILock&) = delete;
};
