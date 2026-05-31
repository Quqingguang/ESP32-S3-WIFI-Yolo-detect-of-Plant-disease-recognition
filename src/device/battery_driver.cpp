/*
 * battery_driver.cpp - 电池电量检测实现
 */

#include "battery_driver.h"
#include "../include/pin_config.h"
#include "../include/system_config.h"

BatteryDriver::BatteryDriver() 
    : initialized(false), voltage(0.0f), percentage(100),
      lastReadTime(0), charging(false) {}

BatteryDriver::~BatteryDriver() {}

bool BatteryDriver::begin() {
    // 配置 ADC
    analogReadResolution(12);  // 12-bit resolution
    analogSetAttenuation(BAT_ADC_ATTEN);
    
    initialized = true;
    update();
    Serial.println("[Battery] Driver initialized");
    return true;
}

float BatteryDriver::readADC() {
    if (!initialized) return 0.0f;
    
    // 多次采样取平均
    const int samples = 10;
    uint32_t sum = 0;
    for (int i = 0; i < samples; i++) {
        sum += analogRead(BAT_LED);
        delayMicroseconds(100);
    }
    
    return (float)sum / samples;
}

float BatteryDriver::calculateVoltage(int adcValue) {
    // ADC 值转换为电压
    // 假设使用分压电阻，实际值需根据硬件调整
    float voltageAtPin = (float)adcValue * ADC_MAX_VOLTAGE / ADC_RESOLUTION;
    
    // 如果使用了分压电阻，需要乘以分压比
    // 例如如果使用了 1/2 分压，则实际电压 = voltageAtPin * 2
    // 这里假设直接测量（无分压），ESP32-S3 最大可测 3.3V
    // 锂电池电压通常 3.0-4.2V，需要使用分压电路
    // 假设使用 2:1 分压（100k+100k）
    float dividerRatio = 2.0f;
    
    return voltageAtPin * dividerRatio;
}

int BatteryDriver::calculatePercentage(float volt) {
    // 基于电压估算电量百分比（线性近似）
    // 锂电池放电曲线并非线性，这里简化处理
    if (volt >= BAT_FULL_VOLTAGE) return 100;
    if (volt <= BAT_EMPTY_VOLTAGE) return 0;
    
    float percent = (volt - BAT_EMPTY_VOLTAGE) / (BAT_FULL_VOLTAGE - BAT_EMPTY_VOLTAGE) * 100.0f;
    return (int)constrain(percent, 0, 100);
}

void BatteryDriver::update() {
    if (!initialized) return;
    
    uint32_t now = millis();
    if (now - lastReadTime < BAT_READ_INTERVAL_MS && lastReadTime != 0) {
        return;  // 未到更新间隔
    }
    
    int adcValue = readADC();
    voltage = calculateVoltage(adcValue);
    percentage = calculatePercentage(voltage);
    lastReadTime = now;
    
    Serial.printf("[Battery] Voltage: %.2fV, Percent: %d%%\n", voltage, percentage);
}

int BatteryDriver::getPercentage() {
    update();
    return percentage;
}

float BatteryDriver::getVoltage() {
    update();
    return voltage;
}

bool BatteryDriver::isCharging() {
    // 如果电压超过满电电压，认为在充电
    update();
    return (voltage > BAT_FULL_VOLTAGE * 0.98f);
}

bool BatteryDriver::isLow() {
    update();
    return (percentage <= BAT_LOW_THRESHOLD);
}

bool BatteryDriver::isCritical() {
    update();
    return (percentage <= 10);
}
