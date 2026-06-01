#include "include/SmartCamTFT.h"// 包含所有头文件，简化 main.cpp 的依赖管理
#include "device/lcd_driver.h" // LCD 驱动
#include "device/touch_driver.h"// 触摸屏驱动
#include "device/camera_driver.h"// 摄像头驱动
#include "device/audio_driver.h"// 音频驱动
#include "device/battery_driver.h"// 电池监测驱动
#include "device/sd_card_driver.h"// SD 卡驱动
#include "device/wifi_manager.h"// WiFi 连接管理器
#include "process/speech_recognizer.h"// 语音识别处理
#include "process/yolo_detector.h"// YOLO 目标检测处理
#include "app/app.h"         // 应用控制器（UI + 业务逻辑）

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

// 启动进度步骤枚举(用作启动动画的状态机)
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

// 播放启动动画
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
// ==================== 主程序入口 ====================
void setup() {
    Serial.begin(115200);
    Serial.println("\n=== SmartCamTFT LVGL ===");

    // === 由于担心开启屏幕后SD的SPI被占用，所以SD 卡最先初始化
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
    wifiMgr.begin(); 
    // WiFiManager 为异步模式，但为安全还是显示进度
    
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

    // LVGL清屏
    lcd.fillRect(0, 0, 240, 320, 0x0000);
    
    Serial.println("[Main] Ready");
}
// ==================== 主循环 ====================
void loop() {
    uint32_t now = millis();
    static uint32_t lastCamUpdate = 0;

    // 摄像头帧率控制 ~20 FPS (50ms)，平衡流畅度与卡顿
    if (now - lastCamUpdate >= 50) {
        camera.update();
        lastCamUpdate = now;
    }

    // 触摸更新
    touch.update();

    // 低频后台更新硬件状态（电池 1s、WiFi 等）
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

    // 短延时让看门狗运行
    delay(1);
}
