/*
 * touch_driver.cpp - FT6236 触摸驱动实现
 */

#include "touch_driver.h"
#include "../include/pin_config.h"
#include "../include/system_config.h"

#define FT6236_ADDR         0x38
#define FT6236_REG_MODE     0x00
#define FT6236_REG_STATUS   0x02
#define FT6236_REG_TOUCH1_XH 0x03
#define FT6236_REG_TOUCH1_XL 0x04
#define FT6236_REG_TOUCH1_YH 0x05
#define FT6236_REG_TOUCH1_YL 0x06
#define FT6236_REG_TOUCH1_WEIGHT 0x07
#define FT6236_REG_TOUCH1_AREA 0x08
#define FT6236_REG_ID_G_MODE 0xA4
#define FT6236_REG_FIRMWARE 0xA6

TouchDriver::TouchDriver() : initialized(false), touched(false), 
    touchStartTime(0), longPressReported(false), callback(nullptr) {
    currentPoint.x = 0;
    currentPoint.y = 0;
    currentPoint.id = 0;
    currentPoint.weight = 0;
    currentPoint.area = 0;
    lastPoint = currentPoint;
    currentEvent.type = TOUCH_NONE;
    currentEvent.timestamp = 0;
}

TouchDriver::~TouchDriver() {
    initialized = false;
}

bool TouchDriver::begin(TwoWire *wire) {
    i2cWire = wire;
    i2cWire->begin(CTP_SDA, CTP_SCL, 400000);
    i2cWire->beginTransmission(FT6236_ADDR);
    if (i2cWire->endTransmission() != 0) {
        Serial.println("[Touch] FT6236 not found!");
        return false;
    }
    i2cWire->beginTransmission(FT6236_ADDR);
    i2cWire->write(FT6236_REG_FIRMWARE);
    i2cWire->endTransmission(false);
    i2cWire->requestFrom((int)FT6236_ADDR, (int)1);
    if (i2cWire->available()) {
        uint8_t fw = i2cWire->read();
        Serial.printf("[Touch] FT6236 Firmware: 0x%02X\n", fw);
    }
    i2cWire->beginTransmission(FT6236_ADDR);
    i2cWire->write(FT6236_REG_ID_G_MODE);
    i2cWire->write(0x00);
    i2cWire->endTransmission();
    initialized = true;
    Serial.println("[Touch] FT6236 initialized successfully");
    return true;
}

bool TouchDriver::update() {
    if (!initialized) return false;
    if (!readRegisters()) {
        if (touched) {
            touched = false;
            currentEvent.type = TOUCH_RELEASE;
            currentEvent.point = lastPoint;
            currentEvent.timestamp = millis();
            longPressReported = false;
            if (callback) callback(currentEvent);
        }
        return false;
    }
    i2cWire->beginTransmission(FT6236_ADDR);
    i2cWire->write(FT6236_REG_STATUS);
    i2cWire->endTransmission(false);
    i2cWire->requestFrom((int)FT6236_ADDR, (int)1);
    if (i2cWire->available()) {
        uint8_t status = i2cWire->read();
        uint8_t touchCount = status & 0x0F;
        if (touchCount > 0) {
            i2cWire->beginTransmission(FT6236_ADDR);
            i2cWire->write(FT6236_REG_TOUCH1_XH);
            i2cWire->endTransmission(false);
            i2cWire->requestFrom((int)FT6236_ADDR, (int)6);
            if (i2cWire->available() >= 6) {
                uint8_t xh = i2cWire->read();
                uint8_t xl = i2cWire->read();
                uint8_t yh = i2cWire->read();
                uint8_t yl = i2cWire->read();
                uint8_t weight = i2cWire->read();
                uint8_t area = i2cWire->read();
                currentPoint.x = ((xh & 0x0F) << 8) | xl;
                currentPoint.y = ((yh & 0x0F) << 8) | yl;
                currentPoint.weight = weight;
                currentPoint.area = area;
                if (!touched) {
                    touched = true;
                    touchStartTime = millis();
                    longPressReported = false;
                    currentEvent.type = TOUCH_TAP;
                    currentEvent.point = currentPoint;
                    currentEvent.timestamp = touchStartTime;
                    if (callback) callback(currentEvent);
                } else {
                    if (!longPressReported && 
                        (millis() - touchStartTime > TOUCH_LONG_PRESS_MS)) {
                        longPressReported = true;
                        currentEvent.type = TOUCH_LONG_PRESS;
                        currentEvent.point = currentPoint;
                        currentEvent.timestamp = millis();
                        if (callback) callback(currentEvent);
                    }
                    if (abs((int)currentPoint.x - (int)lastPoint.x) > 3 ||
                        abs((int)currentPoint.y - (int)lastPoint.y) > 3) {
                        currentEvent.type = TOUCH_DRAG;
                        currentEvent.point = currentPoint;
                        currentEvent.timestamp = millis();
                        if (callback) callback(currentEvent);
                    }
                }
                lastPoint = currentPoint;
                return true;
            }
        } else {
            if (touched) {
                touched = false;
                currentEvent.type = TOUCH_RELEASE;
                currentEvent.point = lastPoint;
                currentEvent.timestamp = millis();
                longPressReported = false;
                if (callback) callback(currentEvent);
            }
        }
    }
    return touched;
}

bool TouchDriver::readRegisters() {
    i2cWire->beginTransmission(FT6236_ADDR);
    return (i2cWire->endTransmission() == 0);
}

TouchEvent TouchDriver::getEvent() {
    TouchEvent event = currentEvent;
    currentEvent.type = TOUCH_NONE;
    return event;
}
