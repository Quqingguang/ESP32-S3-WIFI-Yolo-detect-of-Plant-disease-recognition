/*
 * User_Setup.h - TFT_eSPI 用户配置
 * 基于 ESP32-S3 和 ILI9341
 *
 * 这个文件会被 TFT_eSPI 库使用
 * 如果在 platformio.ini 中定义了 build_flags，则优先使用那里的定义
 */

#ifndef USER_SETUP_H
#define USER_SETUP_H

// ==================== 显示驱动芯片选择 ====================
#define ILI9341_DRIVER

// ==================== 色彩配置 ====================
#define TFT_RGB_ORDER TFT_RGB  // RGB 色彩顺序
#define TFT_INVERSION_ON       // ILI9341 需要反转

// ==================== SPI 接口配置 ====================
#ifndef TFT_CS
#define TFT_CS   10    // 片选
#endif
#ifndef TFT_DC
#define TFT_DC   9     // 数据/命令
#endif
#ifndef TFT_RST
#define TFT_RST  -1    // 复位（不接）
#endif
#ifndef TFT_SCLK
#define TFT_SCLK 12    // SPI 时钟
#endif
#ifndef TFT_MISO
#define TFT_MISO 13    // MISO
#endif
#ifndef TFT_MOSI
#define TFT_MOSI 11    // MOSI
#endif

// ==================== 背光控制 ====================
#ifndef TFT_BL
#define TFT_BL   -1    // 背光（不接）
#endif

// ==================== SPI 配置 ====================
#ifndef SPI_FREQUENCY
#define SPI_FREQUENCY   80000000   // 80MHz SPI
#endif
#ifndef SPI_READ_FREQUENCY
  #define SPI_READ_FREQUENCY  40000000
#endif
#define SPI_TOUCH_FREQUENCY  2500000

// ==================== 字体 ====================
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF
#define SMOOTH_FONT

// ==================== 其他功能 ====================
#define SPI_TRANSACTION
#define SUPPORT_TRANSACTIONS

#endif // USER_SETUP_H

