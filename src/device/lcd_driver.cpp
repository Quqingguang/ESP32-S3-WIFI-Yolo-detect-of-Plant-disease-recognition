/*
 * lcd_driver.cpp - ILI9341 LCD 驱动实现 (使用 Adafruit_ILI9341)
 * 参考已验证的参考代码，直接使用硬件 SPI
 */

#include "lcd_driver.h"
#include "../include/pin_config.h"
#include "../include/system_config.h"
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <TJpg_Decoder.h>

// TFT 对象
static Adafruit_ILI9341 tft = Adafruit_ILI9341(LCD_CS, LCD_DC, LCD_RST);

// ==================== PSRAM 缓冲（用于旋转解码）====================
static uint16_t *g_rotBuffer = NULL;
static int16_t g_rotBufW = 0;
static int16_t g_rotBufH = 0;
static bool g_rotEnabled = false;

// TJpg_Decoder 回调函数
static bool tft_output(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* bitmap) {
    if (g_rotEnabled && g_rotBuffer) {
        // 写入 PSRAM 缓冲区（按原图坐标排列）
        for (int16_t j = 0; j < h; j++) {
            for (int16_t i = 0; i < w; i++) {
                int idx = (y + j) * g_rotBufW + (x + i);
                if (idx >= 0 && idx < g_rotBufW * g_rotBufH) {
                    g_rotBuffer[idx] = bitmap[j * w + i];
                }
            }
        }
        return true;
    }
    int16_t px = x, py = y;
    if (px >= tft.width() || py >= tft.height()) return false;
    if (px + w > tft.width()) w = tft.width() - px;
    if (py + h > tft.height()) h = tft.height() - py;
    tft.drawRGBBitmap(px, py, bitmap, w, h);
    return true;
}

// TFT_eSPI 兼容的颜色定义
#define TFT_BLACK   ILI9341_BLACK
#define TFT_WHITE   ILI9341_WHITE
#define TFT_RED     ILI9341_RED
#define TFT_GREEN   ILI9341_GREEN
#define TFT_BLUE    ILI9341_BLUE
#define TFT_YELLOW  ILI9341_YELLOW
#define TFT_CYAN    ILI9341_CYAN
#define TFT_DARKGREEN ILI9341_DARKGREEN

LCDDriver::LCDDriver() : initialized(false), lastBatteryCheck(0), lastBatteryPercent(-1) {}

LCDDriver::~LCDDriver() {
    if (initialized) {
        tft.fillScreen(TFT_BLACK);
    }
}

bool LCDDriver::begin() {
    // 初始化硬件 SPI，传入 MISO 以便 SD 卡复用
    SPI.begin(LCD_SCLK, LCD_MISO, LCD_MOSI, LCD_CS);
    tft.begin();
    SPI.setFrequency(80000000UL);  // 80MHz - ILI9341 极限
    
    tft.setRotation(0);  // 竖屏 (240x320)
    tft.fillScreen(TFT_BLACK);
    tft.invertDisplay(true);
    
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(1);
    tft.setCursor(10, 10);
    tft.println("Init...");
    
    // 初始化 JPEG 解码器
    TJpgDec.setCallback(tft_output);
    TJpgDec.setSwapBytes(false);  // 不交换字节，提高性能
    
    initialized = true;
    return true;
}

void LCDDriver::displayImage(uint8_t *jpgData, size_t len, uint16_t x, uint16_t y) {
    if (!initialized || !jpgData || len == 0) return;
    TJpgDec.drawJpg(x, y, jpgData, len);
}


// ==================== 显示摄像头帧（左半屏区域）====================
void LCDDriver::displayCameraFrame(uint8_t *fb, size_t len) {
    if (!initialized || !fb || len == 0) return;
    TJpgDec.drawJpg(CAM_VIEW_X, CAM_VIEW_Y, fb, len);
}

// ==================== 显示摄像头帧（带90°旋转，PSRAM缓冲+批量旋转绘制）====================
void LCDDriver::displayCameraFrameRotated(uint8_t *fb, size_t len, uint8_t rotation) {
    if (!initialized || !fb || len == 0) return;
    if (rotation == 0) { displayCameraFrame(fb, len); return; }

    uint16_t jpgW = 0, jpgH = 0;
    if (!TJpgDec.getJpgSize(&jpgW, &jpgH, fb, len)) return;
    if (jpgW == 0 || jpgH == 0) return;

    // 分配 PSRAM 缓冲区（jpgW * jpgH * 2 字节）
    size_t bufSize = jpgW * jpgH * 2;
    uint16_t *buffer = (uint16_t*)ps_malloc(bufSize);
    if (!buffer) { displayCameraFrame(fb, len); return; }

    // 解码到缓冲区
    g_rotBuffer = buffer;
    g_rotBufW = jpgW;
    g_rotBufH = jpgH;
    g_rotEnabled = true;
    TJpgDec.drawJpg(0, 0, fb, len);
    g_rotEnabled = false;
    g_rotBuffer = NULL;

    // 左转90°：目标(dx, dy) ← 源(dy, jpgW-1-dx)
    // 旋转后尺寸：宽=jpgH, 高=jpgW
    int16_t rotW = jpgH;  // 旋转后宽度
    int16_t rotH = jpgW;  // 旋转后高度
    if (rotW > CAM_VIEW_W) rotW = CAM_VIEW_W;
    if (rotH > CAM_VIEW_H) rotH = CAM_VIEW_H;

    // 分配一行缓冲区
    uint16_t *rowBuf = (uint16_t*)malloc(rotW * 2);
    if (!rowBuf) { free(buffer); return; }

    // 逐行旋转并用 drawRGBBitmap 批量绘制
    for (int16_t dy = 0; dy < rotH; dy++) {
        // 第 dy 行目标 = 原图第 dy 列（倒序）
        for (int16_t dx = 0; dx < rotW; dx++) {
            // 目标(dx, dy) = 源(dy, jpgW-1-dx)
            int16_t sy = jpgW - 1 - dx;
            rowBuf[dx] = buffer[sy * jpgW + dy];
        }
        tft.drawRGBBitmap(CAM_VIEW_X, CAM_VIEW_Y + dy, rowBuf, rotW, 1);
    }
    
    free(rowBuf);
    free(buffer);
}

void LCDDriver::drawText(const char *text, uint16_t x, uint16_t y, 
                          uint16_t color, uint16_t bg, uint8_t size) {
    if (!initialized) return;
    // 保持原样
    tft.setTextColor(color, bg);
    tft.setTextSize(size);
    tft.setCursor(x, y);
    tft.print(text);
}

void LCDDriver::drawBattery(int percent) {
    if (!initialized) return;
    if (percent == lastBatteryPercent) return;  // 避免频繁刷新
    
    lastBatteryPercent = percent;
    
    // 清除原来的电池图标区域（右上角）
    tft.fillRect(TFT_WIDTH - 55, 2, 53, 26, TFT_BLUE);
    
    drawBatteryIcon(TFT_WIDTH - 52, 8, percent);
}

void LCDDriver::drawBatteryIcon(int x, int y, int percent) {
    uint16_t color;
    if (percent > 60) {
        color = TFT_GREEN;
    } else if (percent > 20) {
        color = TFT_YELLOW;
    } else {
        color = TFT_RED;
    }
    
    // 电池主体
    tft.drawRect(x, y, 30, 14, TFT_WHITE);
    // 电池头
    tft.fillRect(x + 30, y + 3, 3, 8, TFT_WHITE);
    
    // 电量填充
    int fillWidth = map(constrain(percent, 0, 100), 0, 100, 0, 28);
    tft.fillRect(x + 1, y + 1, fillWidth, 12, color);
    
    // 百分比文字
    char buf[8];
    snprintf(buf, sizeof(buf), "%d%%", percent);
    tft.setTextColor(TFT_WHITE, TFT_BLUE);
    tft.setTextSize(1);
    tft.setCursor(x - 32, y + 3);
    tft.print(buf);
}

void LCDDriver::drawStatusBar(const char *status) {
    if (!initialized) return;
    // 状态栏在顶部 (0,0)~(240,30)
    tft.fillRect(0, 0, 240, 30, TFT_BLUE);
    tft.setTextColor(TFT_WHITE, TFT_BLUE);
    tft.setTextSize(1);
    tft.setCursor(2, 8);
    tft.print(status);
}

void LCDDriver::clearScreen(uint16_t color) {
    if (!initialized) return;
    tft.fillScreen(color);
}

void LCDDriver::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    if (!initialized) return;
    tft.fillRect(x, y, w, h, color);
}

void LCDDriver::drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    if (!initialized) return;
    tft.drawRect(x, y, w, h, color);
}

void LCDDriver::drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color) {
    if (!initialized) return;
    tft.drawFastVLine(x, y, h, color);
}

void LCDDriver::drawButton(const char *text, int16_t x, int16_t y, 
                            int16_t w, int16_t h, uint16_t color, uint16_t textColor) {
    if (!initialized) return;
    tft.fillRect(x, y, w, h, color);
    tft.drawRect(x, y, w, h, TFT_WHITE);
    tft.setTextColor(textColor, color);
    tft.setTextSize(2);
    
    // 文字居中
    int16_t tw = strlen(text) * 12;  // textSize 2 时每个字符约 12px
    tft.setCursor(x + (w - tw) / 2, y + (h - 16) / 2);
    tft.print(text);
    
    // 文字改大：底部重新绘制按钮文字，覆盖可能被摄像头帧覆盖的部分
    // 由于 displayCameraFrame 不覆盖底部 50px，按钮会保留
}

void LCDDriver::setRotation(uint8_t r) {
    if (!initialized) return;
    tft.setRotation(r);
}

// 批量推送像素数据（LVGL flush 使用）
// 支持多行一次性传输，大幅减少 SPI 事务次数
void LCDDriver::pushPixels(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t *colors) {
    if (!initialized || !colors || w <= 0 || h <= 0) return;
    // drawRGBBitmap 内部用 startWrite/setAddrWindow/writeColorPixels/endWrite
    // 一次 SPI 事务完成多行传输，效率远高于逐行 pushPixels
    tft.drawRGBBitmap(x, y, colors, w, h);
}

// ==================== 启动加载动画 ====================

#define LOADER_BG      ILI9341_BLACK
#define LOADER_BAR_FG  ILI9341_GREEN
#define LOADER_BAR_BG  ILI9341_NAVY
#define LOADER_TEXT    ILI9341_WHITE
#define LOADER_ACCENT  ILI9341_CYAN

void LCDDriver::drawBootScreen() {
    if (!initialized) return;
    
    tft.fillScreen(LOADER_BG);
    
    // 标题
    tft.setTextColor(LOADER_ACCENT, LOADER_BG);
    tft.setTextSize(2);
    tft.setCursor(40, 50);
    tft.print("SmartCamTFT");
    
    // 副标题
    tft.setTextColor(ILI9341_LIGHTGREY, LOADER_BG);
    tft.setTextSize(1);
    tft.setCursor(55, 78);
    tft.print("Loading...");
    
    // 进度条外框
    tft.drawRect(20, 120, 200, 16, LOADER_ACCENT);
    tft.drawRect(21, 121, 198, 14, LOADER_ACCENT);
}

void LCDDriver::drawProgressBar(int percent, const char *label) {
    if (!initialized) return;
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    
    // 填充进度
    int fillW = map(percent, 0, 100, 0, 198);
    
    // 先清空再填充（避免重影）
    tft.fillRect(22, 122, 196, 12, LOADER_BAR_BG);
    if (fillW > 0) {
        uint16_t barColor = (percent < 50) ? ILI9341_YELLOW : 
                            (percent < 80) ? ILI9341_GREENYELLOW : LOADER_BAR_FG;
        tft.fillRect(22, 122, fillW, 12, barColor);
    }
    
    // 百分比数字
    tft.setTextColor(LOADER_TEXT, LOADER_BG);
    tft.setTextSize(1);
    char pct[8];
    snprintf(pct, sizeof(pct), "%d%%", percent);
    tft.setCursor(195, 122);
    tft.print(pct);
    
    // 当前步骤标签
    if (label && strlen(label) > 0) {
        tft.fillRect(20, 145, 200, 12, LOADER_BG);
        tft.setTextColor(ILI9341_LIGHTGREY, LOADER_BG);
        tft.setTextSize(1);
        tft.setCursor(22, 145);
        tft.print(label);
    }
}

void LCDDriver::drawSpinner(uint32_t tick) {
    if (!initialized) return;
    
    // 在进度条上方画一个旋转的小弧（4个位置循环）
    const char spinner[] = {'|', '/', '-', '\\'};
    int idx = (tick / 120) % 4;
    
    tft.setTextColor(LOADER_ACCENT, LOADER_BG);
    tft.setTextSize(2);
    
    // 清空旧位置
    tft.fillRect(108, 104, 16, 16, LOADER_BG);
    tft.setCursor(110, 104);
    tft.print(spinner[idx]);
}
