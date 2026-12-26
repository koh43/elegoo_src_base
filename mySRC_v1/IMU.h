#ifndef IMU_H
#define IMU_H

#include <Arduino.h>
#include "I2Cdev.h"
#include "MPU6050.h"

constexpr uint16_t usDelay = 1500; // empirical, to hold sampling to 200 Hz
constexpr uint16_t NFast = 1000;   // the bigger, the better (but slower)
constexpr uint16_t NSlow = 10000;  // ..

constexpr uint8_t iAx = 0;
constexpr uint8_t iAy = 1;
constexpr uint8_t iAz = 2;
constexpr uint8_t iGx = 3;
constexpr uint8_t iGy = 4;
constexpr uint8_t iGz = 5;

constexpr int16_t target[6] = {0, 0, 16384, 0, 0, 0};

class IMU {
public:
    IMU(MPU6050& mpu);
    ~IMU();
    void Init();
    void Update(char* imu_str, size_t imu_str_size);
    void Calibrate();
    void setOffsets(const int16_t offsets[6]);
    void getOffsets(int16_t offsets[6]);
private:
    /*---MPU6050 Calibration Variables---*/
    MPU6050* mpu_;
    VectorInt16 accel_;
    VectorInt16 gyro_;
    int16_t lowOffset_[6] = {0, 0, 0, 0, 0, 0};
    int16_t highOffset_[6] = {0, 0, 0, 0, 0, 0};
    void PullBracketsOut();
    void PullBracketsIn();
    void GetSmoothed(int N, int16_t smoothed[6]);
    uint8_t linesOut_ = 0;
    static constexpr uint8_t linesBetweenHeaders_ = 5;
    void ShowProgress();
    static constexpr uint16_t EEPROM_MAGIC = 0xCA11;
    bool imu_ready_ = false;
    int16_t offsets_[6] = {-3965, -3717, 1169, 68, 42, -19};
    void LoadOffsets();
    void SaveOffsets();
};

#endif // IMU_H