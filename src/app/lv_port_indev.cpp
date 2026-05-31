#include "lv_port_indev.h"
#include "lvgl.h"
#include "device/touch_driver.h"

extern TouchDriver touch;

static void touchpad_read(lv_indev_drv_t *drv, lv_indev_data_t *data) {
    if (touch.isTouching()) {
        TouchPoint p = touch.getPoint();
        data->point.x = p.x;
        data->point.y = p.y;
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

void lv_port_indev_init(void) {
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = touchpad_read;
    lv_indev_drv_register(&indev_drv);
}