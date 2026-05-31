#ifndef LCD_DRIVER_H
#define LCD_DRIVER_H

#include <Arduino.h>
#include <TJpg_Decoder.h>

// 屏幕尺寸定义（竖屏模式 rotation=0）
// ILI9341 原始尺寸 240x320
#ifndef TFT_WIDTH
  #define TFT_WIDTH  240
#endif
#ifndef TFT_HEIGHT
  #define TFT_HEIGHT 320
#endif

// 竖屏布局：
// 状态栏 (0,0)~(240,30) 顶栏
#define STATUS_BAR_H    30

// 摄像头显示区域（HQVGA 240x176，从(0,30)开始）
#define CAM_VIEW_X      0
#define CAM_VIEW_Y      30
#define CAM_VIEW_W      240
#define CAM_VIEW_H      176

// 状态栏位置
#define STATUS_X        0
#define STATUS_Y        0
#define STATUS_W        240
#define STATUS_H        30

// 旋转模式
#define ROTATE_NONE     0        // 不旋转
#define ROTATE_LEFT90   1        // 左转90度
#define ROTATE_180      2        // 旋转180度
#define ROTATE_RIGHT90  3        // 右转90度

class LCDDriver {
public:
    LCDDriver();
    ~LCDDriver();

    bool begin();
    void displayImage(uint8_t *jpgData, size_t len, uint16_t x = 0, uint16_t y = 0);
    void displayCameraFrame(uint8_t *fb, size_t len);
    void displayCameraFrameRotated(uint8_t *fb, size_t len, uint8_t rotation);
    void drawText(const char *text, uint16_t x, uint16_t y, 
                  uint16_t color = 0xFFFF, uint16_t bg = 0x0000, 
                  uint8_t size = 1);
    void drawBattery(int percent);
    void drawStatusBar(const char *status);
    void clearScreen(uint16_t color = 0x0000);
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
    void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
    void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color);
    void drawButton(const char *text, int16_t x, int16_t y, 
                    int16_t w, int16_t h, uint16_t color, uint16_t textColor = 0xFFFF);
    void setRotation(uint8_t r);
    // 用于 LVGL flush 的批量像素推送接口
    // 支持多行一次性传输，大幅减少 SPI 事务次数
    void pushPixels(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t *colors);

    // 启动加载动画
    void drawBootScreen();
    void drawProgressBar(int percent, const char *label);
    void drawSpinner(uint32_t tick);

private:
    bool initialized;
    uint32_t lastBatteryCheck;
    int lastBatteryPercent;
    
    void drawBatteryIcon(int x, int y, int percent);
};

#endif

