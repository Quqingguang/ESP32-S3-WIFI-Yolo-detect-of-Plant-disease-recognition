#include "lv_port_disp.h"
#include "lvgl.h"
#include "device/lcd_driver.h"

extern LCDDriver lcd;

// 由 AppController 在 showSettings() 中设为 true，允许 LVGL 刷新全屏
bool g_allowFullScreen = false;

static void disp_flush(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p) {
    int32_t x1 = area->x1;
    int32_t y1 = area->y1;
    int32_t w = area->x2 - x1 + 1;
    int32_t h = area->y2 - y1 + 1;

    if (!color_p || w <= 0 || h <= 0) {
        lv_disp_flush_ready(drv);
        return;
    }

    // 正常模式下跳过摄像头区域 (y: 30~205)，由 LCD 驱动直接绘制 JPEG
    // 但在设置菜单中允许 LVGL 绘制全屏
    if (!g_allowFullScreen && y1 >= 30 && (y1 + h) <= 206) {
        lv_disp_flush_ready(drv);
        return;
    }

    // 关键优化：使用 drawRGBBitmap 批量传输多行
    // 一次 SPI 事务完成整个脏区域，大幅减少 SPI 开销

    if (y1 < 30 && (y1 + h) > 206) {
        // 跨越摄像头区域，分两段批量写入
        int32_t topH = 30 - y1;
        if (topH > 0) {
            lcd.pushPixels(x1, y1, w, topH, (uint16_t*)color_p);
        }
        int32_t offset = 206 - y1;
        int32_t botH = (y1 + h) - 206;
        if (botH > 0) {
            lcd.pushPixels(x1, 206, w, botH, (uint16_t*)(color_p + offset * w));
        }
        lv_disp_flush_ready(drv);
        return;
    }

    // 单段区域：一次性批量写入所有行！
    lcd.pushPixels(x1, y1, w, h, (uint16_t*)color_p);

    lv_disp_flush_ready(drv);
}

void lv_port_disp_init(void) {
    static lv_disp_draw_buf_t draw_buf;
    static lv_color_t buf[240 * 40];
    lv_disp_draw_buf_init(&draw_buf, buf, NULL, 240 * 40);
    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.draw_buf = &draw_buf;
    disp_drv.flush_cb = disp_flush;
    disp_drv.hor_res = 240;
    disp_drv.ver_res = 320;
    disp_drv.full_refresh = 0;  // 只刷新脏区域，减少 SPI 写入
    lv_disp_drv_register(&disp_drv);
}