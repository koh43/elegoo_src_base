#include "SerialHandler.h"

void SerialHandler::receiveData(HardwareSerial& serial) {
    if (serial.available() == 0) {
        lastDataSize_ = 0;
        lastData_[0] = '\0';
        return;
    }
    lastDataSize_ = serial.readBytesUntil('\n', lastData_, DATA_BUFFER_SIZE - 1);
    lastData_[lastDataSize_] = '\0';
}

const char* SerialHandler::getLastData() const {
    return lastData_;
}

size_t SerialHandler::getLastDataSize() const {
    return lastDataSize_;
}
