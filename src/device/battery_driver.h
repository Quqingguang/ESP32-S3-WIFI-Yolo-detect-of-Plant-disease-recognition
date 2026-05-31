/*
 * battery_driver.h - 电池电量检测驱动
 */

#ifndef BATTERY_DRIVER_H
#define BATTERY_DRIVER_H

#include <Arduino.h>

class BatteryDriver {
public:
    BatteryDriver();
    ~BatteryDriver();

    bool begin();
    int getPercentage();          // 获取电量百分比
    float getVoltage();           // 获取电池电压
    void update();               // 更新电量数据
    
    bool isCharging();            // 是否在充电
    bool isLow();                 // 是否低电量
    bool isCritical();            // 是否严重低电量

private:
    bool initialized;
    float voltage;
    int percentage;
    uint32_t lastReadTime;
    bool charging;
    
    float readADC();
    float calculateVoltage(int adcValue);
    int calculatePercentage(float voltage);
};

#endif // BATTERY_DRIVER_H
