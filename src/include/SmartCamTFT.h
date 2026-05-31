/*
 * SmartCamTFT.h - 智能摄像头 TFT 项目主头文件
 * ESP32-S3-R8N16 全功能图像识别系统
 */

#ifndef SMARTCAMTFT_H
#define SMARTCAMTFT_H

/*
 * SmartCamTFT.h - 智能摄像头 TFT 项目主头文件
 * ESP32-S3-R8N16 智能摄像头系统
 */
#include "pin_config.h"
#include "system_config.h"

#include "../device/lcd_driver.h"
#include "../device/touch_driver.h"
#include "../device/camera_driver.h"
#include "../device/audio_driver.h"
#include "../device/battery_driver.h"
#include "../device/sd_card_driver.h"

#include "../process/speech_recognizer.h"

// 应用模式
typedef enum {
    APP_MODE_CAMERA = 0,       // 摄像头预览模式
    APP_MODE_PHOTO_VIEW,       // 照片浏览模式
    APP_MODE_SETTINGS,         // 设置模式
    APP_MODE_MAX
} AppMode;

// 系统状态
typedef struct {
    AppMode currentMode;
    bool cameraRunning;
    bool audioEnabled;
    bool speechRecognitionOn;
    int batteryPercent;
    float batteryVoltage;
    int fps;                    // 帧率
    uint32_t upTime;           // 运行时间（秒）
    uint32_t photoCount;       // 已拍摄照片数
    char statusMessage[64];
} SystemStatus;

// 全局系统对象
extern LCDDriver lcd;
extern TouchDriver touch;
extern CameraDriver camera;
extern AudioDriver audio;
extern BatteryDriver battery;
extern SDCardDriver sdCard;
extern SpeechRecognizer speechRec;
extern SystemStatus sysStatus;

// 系统函数
void setupSystem();
void updateSystem();
void handleTouch(TouchEvent event);
void switchMode(AppMode newMode);
void takePhoto();
void savePhoto();

#endif // SMARTCAMTFT_H

