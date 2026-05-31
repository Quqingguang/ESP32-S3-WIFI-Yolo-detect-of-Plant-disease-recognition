#ifndef APP_CONTROLLER_H
#define APP_CONTROLLER_H

#include <Arduino.h>
#include "lvgl.h"
#include "../process/yolo_detector.h"
#include "esp_camera.h"

// 主题颜色模式
typedef enum {
    THEME_LIGHT = 0,
    THEME_DARK
} ThemeMode;

class AppController {
public:
    AppController();
    ~AppController();

    void setup();
    void loop();
    void onCameraFrame(camera_fb_t *fb);
    void onClassifyResult(ClassifyResult *result);

    void startYolo();
    void stopYolo();
    bool isYoloActive() const;
    void cycleVoiceMode();
    
    // Setup 菜单（二级菜单，4 个选项）
    void showSettings();
    void setYoloDetector(YoloDetector *detector) { yoloDetector = detector; }

    ThemeMode getTheme() const { return theme; }
    void setTheme(ThemeMode t);

    // 供静态回调使用
    bool inSettings;

private:
    bool initialized;
    YoloDetector *yoloDetector;
    bool yoloActive;
    bool yoloFramePending;
    uint32_t lastYoloSendTime;

    ClassifyResult currentResult;
    bool hasNewResult;

    lv_obj_t *ui_cameraImg;
    lv_obj_t *ui_statusLabel;
    lv_obj_t *ui_resultLabel;

    int voiceMode;
    uint32_t settingsEnterTime;
    int frameCount;
    int currentFps;
    lv_timer_t *voiceTimer;
    ThemeMode theme;
    
    lv_obj_t *setupScr;  // 当前 setup 页面引用

    static const uint32_t YOLO_FRAME_INTERVAL_MS = 200;
    static const uint32_t SETTINGS_TIMEOUT_MS = 30000;

    void updateStatusBar();
    void updateResultDisplay();

    // Setup 子页面
    void showInfoPage();
    void showSDExplorerPage();
    void showThemePage();
    void showWiFiPage();
    
    // 返回主页面（恢复摄像头）
    void returnToMain();

    // 静态回调转发
    static void onClassifyResultStatic(ClassifyResult *r);
};

#endif