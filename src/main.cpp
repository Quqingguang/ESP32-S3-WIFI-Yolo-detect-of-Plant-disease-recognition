/*
 * main.cpp - SmartCamTFT 主程序（LVGL封装版）
 * 职责：硬件初始化，摄像头回调，启动AppController
 */

#include "include/SmartCamTFT.h"
#include "device/lcd_driver.h"
#include "device/touch_driver.h"
#include "device/camera_driver.h"
#include "device/audio_driver.h"
#include "device/battery_driver.h"
#include "device/sd_card_driver.h"
#include "device/wifi_manager.h"
#include "process/speech_recognizer.h"
#include "process/yolo_detector.h"
#include "app/app.h"          // 业务+UI封装

// 全局硬件对象
LCDDriver lcd;
TouchDriver touch;
CameraDriver camera;
AudioDriver audio;
BatteryDriver battery;
SDCardDriver sdCard;
SpeechRecognizer speechRec;
SystemStatus sysStatus;
WiFiManager wifiMgr;
YoloDetector yoloDetector;

// 全局App控制器
AppController app;

// 摄像头帧回调
void onCameraFrame(camera_fb_t *fb) {
    if (fb) app.onCameraFrame(fb);
}

// WiFi连接回调
void onWiFiConnected() {
    Serial.println("[Main] WiFi connected");
    yoloDetector.begin(PC_HOST_IP, PC_WS_PORT);
}

// 启动进度步骤枚举
enum BootStep {
    BOOT_SD = 0,
    BOOT_LCD,
    BOOT_CAMERA,
    BOOT_TOUCH,
    BOOT_AUDIO,
    BOOT_BATTERY,
    BOOT_SPEECH,
    BOOT_WIFI,
    BOOT_APP,
    BOOT_DONE
};

static const char* BOOT_LABELS[] = {
    "Mounting SD Card...",
    "Initializing LCD...",
    "Starting Camera...",
    "Calibrating Touch...",
    "Initializing Audio...",
    "Reading Battery...",
    "Loading Speech...",
    "Connecting WiFi...",
    "Starting Interface...",
    ""
};

static uint32_t s_bootTick = 0;

void bootAnimationTask(BootStep step) {
    uint32_t now = millis();
    // 更新旋转动画（每 120ms 变一次）
    if (now - s_bootTick > 120) {
        lcd.drawSpinner(now);
        s_bootTick = now;
    }
    
    int percent = ((int)step * 100) / (int)BOOT_DONE;
    if (percent > 100) percent = 100;
    
    const char *label = (step <= BOOT_DONE) ? BOOT_LABELS[step] : "";
    lcd.drawProgressBar(percent, label);
}

void setup() {
    Serial.begin(115200);
    Serial.println("\n=== SmartCamTFT LVGL ===");

    // === SD 卡最先初始化（在 LCD 之前，独占 SPI 总线）===
    // 注意：此时还没有 LCD 显示，进度显示在串口上
    Serial.println("[Boot] Step 1: Initializing SD Card...");
    bootAnimationTask(BOOT_SD);
    sdCard.begin();
    delay(100);

    // LCD
    lcd.begin();
    lcd.drawBootScreen();
    bootAnimationTask(BOOT_LCD);
    delay(200);

    // 摄像头
    bootAnimationTask(BOOT_CAMERA);
    if (camera.begin()) {
        camera.setFrameCallback(onCameraFrame);
    } else {
        // 显示错误但不死循环，让其他硬件继续初始化
        Serial.println("[Main] Camera init failed, continuing...");
        lcd.drawProgressBar(((int)BOOT_CAMERA * 100) / (int)BOOT_DONE, "Camera FAILED, continue...");
        delay(1000);
    }

    // 触摸
    bootAnimationTask(BOOT_TOUCH);
    touch.begin();
    delay(50);

    // 音频
    bootAnimationTask(BOOT_AUDIO);
    audio.begin();
    delay(50);

    // 电池
    bootAnimationTask(BOOT_BATTERY);
    battery.begin();

    // 语音识别
    bootAnimationTask(BOOT_SPEECH);
    speechRec.begin();

    // WiFi - 改为非阻塞方式，不等待连接完成
    bootAnimationTask(BOOT_WIFI);
    wifiMgr.setConnectedCallback(onWiFiConnected);
    wifiMgr.begin();  // 注意：WiFiManager::begin 里仍然有阻塞循环
    // 我们修改了 WiFiManager 为异步模式，但为安全还是显示进度
    
    // 设置YOLO检测器到app
    bootAnimationTask(BOOT_APP);
    app.setYoloDetector(&yoloDetector);

    // 启动App（LVGL UI初始化）
    app.setup();
    
    // 完成
    bootAnimationTask(BOOT_DONE);
    delay(500);

    // 启动摄像头流
    camera.startStreaming();

    // 清屏交给 LVGL
    lcd.fillRect(0, 0, 240, 320, 0x0000);
    
    Serial.println("[Main] Ready");
}

void loop() {
    uint32_t now = millis();
    static uint32_t lastCamUpdate = 0;

    // 摄像头帧率控制 ~8 FPS (125ms)，平衡流畅度与卡顿
    if (now - lastCamUpdate >= 125) {
        camera.update();
        lastCamUpdate = now;
    }

    // 触摸更新（高频，但 I2C 自身有速率）
    touch.update();

    // 低频更新硬件状态（电池 1s、WiFi 等）
    static uint32_t lastHwUpdate = 0;
    if (now - lastHwUpdate >= 250) {
        battery.update();
        sysStatus.batteryPercent = battery.getPercentage();
        sysStatus.batteryVoltage = battery.getVoltage();
        wifiMgr.update();
        yoloDetector.update();
        lastHwUpdate = now;
    }

    // LVGL 处理（UI 刷新、状态栏更新等）
    app.loop();

    // 短延时让 WDT 运行
    delay(1);
}
