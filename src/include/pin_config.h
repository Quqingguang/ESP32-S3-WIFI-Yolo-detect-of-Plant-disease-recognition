/*
 * pin_config.h - 硬件引脚定义
 * 基于 ESP32-S3-R8N16
 *
 * ⚠️ 所有引脚定义集中在至此文件中，
 *    修改引脚只需修改此文件，不需修改其他源文件！
 */

#ifndef PIN_CONFIG_H
#define PIN_CONFIG_H

// ==================== LCD (SPI + ILI9341) ====================
#define LCD_CS      10
#define LCD_DC      9
#define LCD_RST     -1      // 不接
#define LCD_SCLK    12
#define LCD_MISO    13
#define LCD_MOSI    11
#define LCD_LED     -1      // 不接（背光控制）

// TFT_eSPI 兼容的宏名（如果使用 TFT_eSPI 需要这些，TFT_eSPI 会检查 TFT_CS 等）
#ifndef TFT_CS
  #define TFT_CS      LCD_CS
#endif
#ifndef TFT_DC
  #define TFT_DC      LCD_DC
#endif
#ifndef TFT_RST
  #define TFT_RST     LCD_RST
#endif
#ifndef TFT_SCLK
  #define TFT_SCLK    LCD_SCLK
#endif
#ifndef TFT_MOSI
  #define TFT_MOSI    LCD_MOSI
#endif
#ifndef TFT_MISO
  #define TFT_MISO    LCD_MISO
#endif
#ifndef TFT_BL
  #define TFT_BL      LCD_LED
#endif

// ==================== SD Card (共用 SPI，独立 CS) ====================
#define SD_CS       21      // SD 卡片选

// ==================== Touch (I2C + FT6236) ====================
#define CTP_SDA     39
#define CTP_SCL     38
#define CTP_RST     -1      // 不接
#define CTP_INT     40

// ==================== SOUND - MAX98357 (I2S 输出) ====================
#define I2S_SPK_DIN     2
#define I2S_SPK_LRC     42
#define I2S_SPK_BCLK    41

// ==================== 电池检测 ====================
#define BAT_LED         14       // 电池指示灯/检测引脚（ADC）

// ==================== MIC - ICS43434 (I2S 输入) ====================
#define I2S_MIC_DOUT    1
#define I2S_MIC_LRC     42      // 与扬声器共用 LRC/WS
#define I2S_MIC_BCLK    41      // 与扬声器共用 BCLK

// ==================== CAM - OV5640 ====================
#define CAM_PWDN_GPIO   -1
#define CAM_RESET_GPIO  -1
#define CAM_XCLK_GPIO   15
#define CAM_SIOD_GPIO   4
#define CAM_SIOC_GPIO   5
#define CAM_Y9_GPIO     17
#define CAM_Y8_GPIO     18
#define CAM_Y7_GPIO     8
#define CAM_Y6_GPIO     19
#define CAM_Y5_GPIO     47
#define CAM_Y4_GPIO     45
#define CAM_Y3_GPIO     48
#define CAM_Y2_GPIO     20
  #define CAM_VSYNC_GPIO  6
#define CAM_HREF_GPIO   7
#define CAM_PCLK_GPIO   16
// ==================== 电池参数 ====================
#define BAT_FULL_VOLTAGE    1.8f    // 满电电压
#define BAT_EMPTY_VOLTAGE   1.0f    // 空电电压
#define ADC_MAX_VOLTAGE     1.5f    // ADC 参考电压
#define ADC_RESOLUTION      4095    // 12-bit ADC

// I2S 配置
#define I2S_SAMPLE_RATE     16000
#define I2S_BITS_PER_SAMPLE 16

#endif // PIN_CONFIG_H

