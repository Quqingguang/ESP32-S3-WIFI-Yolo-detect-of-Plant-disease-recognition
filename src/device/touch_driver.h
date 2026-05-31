/*
 * touch_driver.h - FT6236 触摸驱动
 */

#ifndef TOUCH_DRIVER_H
#define TOUCH_DRIVER_H

#include <Arduino.h>
#include <Wire.h>

// 触摸点结构
typedef struct {
    uint16_t x;
    uint16_t y;
    uint8_t id;
    uint8_t weight;
    uint8_t area;
} TouchPoint;

// 触摸事件类型
typedef enum {
    TOUCH_NONE = 0,
    TOUCH_TAP,
    TOUCH_DRAG,
    TOUCH_LONG_PRESS,
    TOUCH_RELEASE
} TouchEventType;

// 触摸事件
typedef struct {
    TouchEventType type;
    TouchPoint point;
    uint32_t timestamp;
} TouchEvent;

class TouchDriver {
public:
    TouchDriver();
    ~TouchDriver();

    bool begin(TwoWire *wire = &Wire);
    bool update();  // 更新触摸状态
    TouchEvent getEvent();  // 获取触摸事件
    
    bool isTouching() { return touched; }
    TouchPoint getPoint() { return currentPoint; }
    
    // 触摸回调
    typedef void (*TouchCallback)(TouchEvent event);
    void setCallback(TouchCallback cb) { callback = cb; }

private:
    TwoWire *i2cWire;
    bool initialized;
    bool touched;
    TouchPoint currentPoint;
    TouchPoint lastPoint;
    TouchEvent currentEvent;
    
    uint32_t touchStartTime;
    bool longPressReported;
    
    TouchCallback callback;
    
    bool readRegisters();
    bool checkGesture();
};

#endif // TOUCH_DRIVER_H
