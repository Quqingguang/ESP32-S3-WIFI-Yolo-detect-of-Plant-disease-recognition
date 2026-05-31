/*
 * app.cpp - SmartCamTFT 应用控制器
 * 主界面 + Setup 二级菜单（INFO/SD卡浏览/主题/WiFi选择）
 * 退出 Setup 时自动恢复摄像头流
 */

#include "app.h"
#include "ui.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "../device/cn_font.h"
#include "../device/lcd_driver.h"
#include "../device/audio_driver.h"
#include "../device/battery_driver.h"
#include "../device/camera_driver.h"
#include "../device/sd_card_driver.h"
#include "../device/wifi_manager.h"
#include "../include/wifi_config.h"
#include "esp_camera.h"
#include <WiFi.h>
#include "../include/SmartCamTFT.h"

extern LCDDriver lcd;
extern AudioDriver audio;
extern BatteryDriver battery;
extern SDCardDriver sdCard;
extern SystemStatus sysStatus;
extern WiFiManager wifiMgr;

extern bool g_allowFullScreen;

// 主题颜色变量
static lv_color_t clr_bg, clr_card, clr_text, clr_accent;

static void applyThemeColors(ThemeMode mode) {
    if (mode == THEME_LIGHT) {
        clr_bg     = lv_color_hex(0xF5F5F5);
        clr_card   = lv_color_hex(0xFFFFFF);
        clr_text   = lv_color_hex(0x222222);
        clr_accent = lv_color_hex(0x1976D2);
    } else {
        clr_bg     = lv_color_hex(0x1E1E1E);
        clr_card   = lv_color_hex(0x2D2D2D);
        clr_text   = lv_color_hex(0xE0E0E0);
        clr_accent = lv_color_hex(0x64B5F6);
    }
}

AppController::AppController()
    : initialized(false), yoloDetector(nullptr),
      yoloActive(false), yoloFramePending(false), lastYoloSendTime(0),
      hasNewResult(false), ui_cameraImg(nullptr), ui_statusLabel(nullptr), ui_resultLabel(nullptr),
      voiceMode(0), inSettings(false), settingsEnterTime(0), frameCount(0), currentFps(0),
      voiceTimer(nullptr), theme(THEME_LIGHT), setupScr(nullptr)
{
    memset(&currentResult, 0, sizeof(currentResult));
    applyThemeColors(THEME_LIGHT);
}

AppController::~AppController() {
    if (voiceTimer) lv_timer_del(voiceTimer);
}

void AppController::setup() {
    lv_init();
    lv_port_disp_init();
    lv_port_indev_init();
    ui_init();

    ui_cameraImg = ::ui_cameraImg;
    ui_statusLabel = ::ui_statusLabel;
    ui_resultLabel = ::ui_resultLabel;

    initialized = true;
    Serial.println("[App] Setup complete");
}

void AppController::loop() {
    if (!initialized) return;
    lv_timer_handler();

    if (!inSettings) {
        static uint32_t lastSec = 0;
        uint32_t now = millis();
        if (now - lastSec >= 1000) {
            currentFps = frameCount;
            frameCount = 0;
            updateStatusBar();
            lastSec = now;
        }
        if (hasNewResult && currentResult.valid) {
            hasNewResult = false;
            updateResultDisplay();
            if (voiceMode >= 1) {
                char buf[128];
                snprintf(buf, sizeof(buf), "%s, %.0f percent",
                         currentResult.class_name, currentResult.confidence * 100);
                audio.speak(buf);
            }
        }
        if (yoloActive && yoloFramePending && (now - lastYoloSendTime > 2000))
            yoloFramePending = false;
    }

    // Setup 超时返回（30秒）
    if (inSettings && (millis() - settingsEnterTime > SETTINGS_TIMEOUT_MS)) {
        returnToMain();
    }
}

void AppController::setTheme(ThemeMode t) {
    theme = t;
    applyThemeColors(t);
    if (ui_scr_main) {
        lv_obj_set_style_bg_color(ui_scr_main, clr_bg, 0);
    }
}

void AppController::updateStatusBar() {
    if (!ui_statusLabel) return;
    char buf[64];
    if (yoloActive) {
        const char *ws = "OFF";
        if (yoloDetector)
            ws = yoloDetector->isConnected() ? (yoloFramePending ? "BSY" : "ON") : "WT";
        snprintf(buf, sizeof(buf), "识别:%s F:%d 电量:%d%%", ws, currentFps, sysStatus.batteryPercent);
    } else {
        snprintf(buf, sizeof(buf), "摄像头 FPS:%d 电量:%d%%", currentFps, sysStatus.batteryPercent);
    }
    lv_obj_set_style_text_font(ui_statusLabel, &lv_font_montserrat_12, 0);
    lv_label_set_text(ui_statusLabel, buf);
}

void AppController::updateResultDisplay() {
    if (!ui_resultLabel) return;
    char buf[64];
    if (currentResult.valid) {
        snprintf(buf, sizeof(buf), "%s (%.1f%%)", currentResult.class_name,
                 currentResult.confidence * 100);
    } else {
        snprintf(buf, sizeof(buf), "无结果");
    }
    lv_obj_set_style_text_font(ui_resultLabel, &lv_font_montserrat_14, 0);
    lv_label_set_text(ui_resultLabel, buf);
}

void AppController::onCameraFrame(camera_fb_t *fb) {
    if (!fb || !fb->buf) return;
    frameCount++;
    lcd.displayCameraFrame(fb->buf, fb->len);

    if (yoloActive && yoloDetector && yoloDetector->isConnected() && !yoloFramePending) {
        uint32_t now = millis();
        if (now - lastYoloSendTime >= YOLO_FRAME_INTERVAL_MS) {
            lastYoloSendTime = now;
            yoloFramePending = true;
            yoloDetector->sendFrame(fb->buf, fb->len);
        }
    }
}

void AppController::onClassifyResult(ClassifyResult *result) {
    if (!result) return;
    memcpy(&currentResult, result, sizeof(ClassifyResult));
    hasNewResult = true;
    yoloFramePending = false;
}

void AppController::startYolo() {
    if (!yoloDetector) return;
    yoloActive = true;
    yoloFramePending = false;
    hasNewResult = false;
    memset(&currentResult, 0, sizeof(currentResult));
    yoloDetector->setResultCallback(onClassifyResultStatic);
    if (!yoloDetector->isConnected()) yoloDetector->begin();
    if (ui_resultLabel) {
        lv_label_set_text(ui_resultLabel, "分类器就绪");
        lv_obj_set_style_text_font(ui_resultLabel, &lv_font_montserrat_14, 0);
    }
    updateStatusBar();
}

void AppController::stopYolo() {
    yoloActive = false;
    yoloFramePending = false;
    hasNewResult = false;
    memset(&currentResult, 0, sizeof(currentResult));
    if (ui_resultLabel) lv_label_set_text(ui_resultLabel, "");
    updateStatusBar();
}

bool AppController::isYoloActive() const { return yoloActive; }

void AppController::onClassifyResultStatic(ClassifyResult *r) {
    extern AppController app;
    app.onClassifyResult(r);
}

void AppController::cycleVoiceMode() {
    voiceMode = (voiceMode + 1) % 2;
    if (ui_resultLabel) {
        lv_label_set_text(ui_resultLabel, voiceMode == 0 ? "语音: 文本模式" : "语音: 播报模式");
        lv_obj_set_style_text_font(ui_resultLabel, &cn_font_12, 0);
    }
    if (voiceTimer) { lv_timer_del(voiceTimer); voiceTimer = nullptr; }
    voiceTimer = lv_timer_create([](lv_timer_t *t) {
        AppController *self = (AppController *)t->user_data;
        if (self && self->ui_resultLabel) lv_label_set_text(self->ui_resultLabel, "");
        self->voiceTimer = nullptr;
        lv_timer_del(t);
    }, 2000, this);
    lv_timer_set_repeat_count(voiceTimer, 1);
}

// ==================== 返回主页面（恢复摄像头）====================
void AppController::returnToMain() {
    inSettings = false;
    g_allowFullScreen = false;
    setupScr = nullptr;

    if (ui_scr_main) lv_scr_load(ui_scr_main);

    // 每次返回主页面都重新启动摄像头流
    extern CameraDriver camera;
    Serial.println("[App] Restarting camera...");
    camera.startStreaming();
}

// ==================== Setup 主菜单（4 个选项）====================
void AppController::showSettings() {
    inSettings = true;
    settingsEnterTime = millis();

    // 停止摄像头
    extern CameraDriver camera;
    camera.stopStreaming();
    g_allowFullScreen = true;

    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, 240, 320);
    lv_obj_set_style_bg_color(scr, clr_bg, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    setupScr = scr;

    // 标题
    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "设 置");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);
    lv_obj_set_style_text_color(title, clr_accent, 0);
    lv_obj_set_style_text_font(title, &cn_font_12, 0);

    // 4 个菜单按钮（使用 extern app 方式避免 this 捕获问题）
    const char *labels[4] = {"系统信息", "SD 卡", "主题", "WiFi"};
    uint32_t colors[4] = {0x1976D2, 0x388E3C, 0x7B1FA2, 0xE65100};

    for (int i = 0; i < 4; i++) {
        lv_obj_t *btn = lv_btn_create(scr);
        lv_obj_set_size(btn, 200, 34);
        lv_obj_set_pos(btn, 20, 38 + i * 38);
        lv_obj_set_style_bg_color(btn, lv_color_hex(colors[i]), 0);
        lv_obj_set_style_shadow_width(btn, 3, 0);

        lv_obj_t *lbl = lv_label_create(btn);
        lv_label_set_text(lbl, labels[i]);
        lv_obj_set_style_text_color(lbl, lv_color_hex(0xFFFFFF), 0);
        lv_obj_set_style_text_font(lbl, &cn_font_12, 0);
        lv_obj_center(lbl);

        lv_obj_add_event_cb(btn, [](lv_event_t *e) {
            int idx = (int)(uintptr_t)lv_event_get_user_data(e);
            extern AppController app;
            switch (idx) {
                case 0: app.showInfoPage(); break;
                case 1: app.showSDExplorerPage(); break;
                case 2: app.showThemePage(); break;
                case 3: app.showWiFiPage(); break;
            }
        }, LV_EVENT_CLICKED, (void*)(uintptr_t)i);
    }

    // 底部状态
    lv_obj_t *bottom = lv_label_create(scr);
    char bot[64];
    snprintf(bot, sizeof(bot), "电量:%d%% FPS:%d", sysStatus.batteryPercent, currentFps);
    lv_label_set_text(bottom, bot);
    lv_obj_align(bottom, LV_ALIGN_BOTTOM_LEFT, 8, -8);
    lv_obj_set_style_text_color(bottom, clr_text, 0);
    lv_obj_set_style_text_font(bottom, &lv_font_montserrat_12, 0);

    // Exit 按钮
    lv_obj_t *btn_exit = lv_btn_create(scr);
    lv_obj_set_size(btn_exit, 60, 28);
    lv_obj_align(btn_exit, LV_ALIGN_BOTTOM_RIGHT, -8, -8);
    lv_obj_set_style_bg_color(btn_exit, lv_color_hex(0x888888), 0);
    lv_obj_t *lbl_exit = lv_label_create(btn_exit);
    lv_label_set_text(lbl_exit, "返回");
    lv_obj_set_style_text_font(lbl_exit, &cn_font_12, 0);
    lv_obj_set_style_text_color(lbl_exit, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(lbl_exit);
    lv_obj_add_event_cb(btn_exit, [](lv_event_t*) {
        extern AppController app;
        app.returnToMain();
    }, LV_EVENT_CLICKED, NULL);

    lv_scr_load(scr);
}

// ==================== INFO 页面 ====================
void AppController::showInfoPage() {
    settingsEnterTime = millis();

    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, 240, 320);
    lv_obj_set_style_bg_color(scr, clr_bg, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "系统信息");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);
    lv_obj_set_style_text_color(title, clr_accent, 0);
    lv_obj_set_style_text_font(title, &cn_font_12, 0);

    // 使用预收集的静态信息（不访问 SPI 总线！）
    char info[320] = "";
    snprintf(info, sizeof(info),
        "主控: ESP32-S3 R8N16\n"
        "屏幕: ILI9341 240x320\n"
        "摄像头: OV5640\n"
        "帧率: %d FPS\n"
        "电量: %d%% (%.2fV)\n"
        "PSRAM: %s\n"
        "堆内存: %d\n"
        "WiFi: %s\n"
        "IP: %s\n",
        currentFps,
        sysStatus.batteryPercent, sysStatus.batteryVoltage,
        psramFound() ? "正常" : "无",
        ESP.getFreeHeap(),
        (WiFi.status() == WL_CONNECTED) ? wifiMgr.getCurrentSSID() : "未连接",
        (WiFi.status() == WL_CONNECTED) ? wifiMgr.getLocalIPString() : "0.0.0.0"
    );

    lv_obj_t *label = lv_label_create(scr);
    lv_label_set_text(label, info);
    lv_obj_set_pos(label, 8, 35);
    lv_obj_set_size(label, 224, 200);
    lv_obj_set_style_text_color(label, clr_text, 0);
    lv_obj_set_style_bg_color(label, clr_card, 0);
    lv_obj_set_style_bg_opa(label, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(label, 6, 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_12, 0);

    // 返回
    lv_obj_t *btn_back = lv_btn_create(scr);
    lv_obj_set_size(btn_back, 180, 30);
    lv_obj_align(btn_back, LV_ALIGN_BOTTOM_MID, 0, -8);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x888888), 0);
    lv_obj_t *lbl_b = lv_label_create(btn_back);
    lv_label_set_text(lbl_b, "返回");
    lv_obj_set_style_text_font(lbl_b, &cn_font_12, 0);
    lv_obj_set_style_text_color(lbl_b, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(lbl_b);
    lv_obj_add_event_cb(btn_back, [](lv_event_t*) {
        extern AppController app;
        app.showSettings();
    }, LV_EVENT_CLICKED, NULL);

    lv_scr_load(scr);
}

// ==================== SD 卡浏览页面 ====================
void AppController::showSDExplorerPage() {
    settingsEnterTime = millis();

    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, 240, 320);
    lv_obj_set_style_bg_color(scr, clr_bg, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "SD 卡");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);
    lv_obj_set_style_text_color(title, clr_accent, 0);
    lv_obj_set_style_text_font(title, &cn_font_12, 0);

    // 只使用缓存数据，不直接访问 SD 卡（避免 SPI 总线冲突）
    // 缓存在 SDCardDriver::begin() 时已自动建立
    String content;
    if (sdCard.isCacheValid()) {
        content = sdCard.getCachedFileList();
    } else if (sdCard.isMounted()) {
        content = "缓存不可用";
    } else {
        content = "SD 卡未挂载";
    }

    // 显示内容
    lv_obj_t *txt = lv_label_create(scr);
    lv_label_set_text(txt, content.c_str());
    lv_obj_set_pos(txt, 8, 35);
    lv_obj_set_size(txt, 224, 200);
    lv_obj_set_style_text_color(txt, clr_text, 0);
    lv_obj_set_style_bg_color(txt, clr_card, 0);
    lv_obj_set_style_bg_opa(txt, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(txt, 6, 0);
    lv_obj_set_style_text_font(txt, &lv_font_montserrat_12, 0);

    // 返回
    lv_obj_t *btn_back = lv_btn_create(scr);
    lv_obj_set_size(btn_back, 180, 30);
    lv_obj_align(btn_back, LV_ALIGN_BOTTOM_MID, 0, -8);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x888888), 0);
    lv_obj_t *lbl_b = lv_label_create(btn_back);
    lv_label_set_text(lbl_b, "返回");
    lv_obj_set_style_text_font(lbl_b, &cn_font_12, 0);
    lv_obj_set_style_text_color(lbl_b, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(lbl_b);
    lv_obj_add_event_cb(btn_back, [](lv_event_t*) {
        extern AppController app;
        app.showSettings();
    }, LV_EVENT_CLICKED, NULL);

    lv_scr_load(scr);
}

// ==================== 主题选择页面 ====================
void AppController::showThemePage() {
    settingsEnterTime = millis();

    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, 240, 320);
    lv_obj_set_style_bg_color(scr, clr_bg, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "主 题");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);
    lv_obj_set_style_text_color(title, clr_accent, 0);
    lv_obj_set_style_text_font(title, &cn_font_12, 0);

    char cur[32];
    snprintf(cur, sizeof(cur), "当前: %s", theme == THEME_LIGHT ? "浅色" : "深色");
    lv_obj_t *curr = lv_label_create(scr);
    lv_label_set_text(curr, cur);
    lv_obj_align(curr, LV_ALIGN_TOP_MID, 0, 32);
    lv_obj_set_style_text_color(curr, clr_accent, 0);
    lv_obj_set_style_text_font(curr, &cn_font_12, 0);

    // 浅色主题
    lv_obj_t *btn_light = lv_btn_create(scr);
    lv_obj_set_size(btn_light, 180, 40);
    lv_obj_set_pos(btn_light, 30, 60);
    lv_obj_set_style_bg_color(btn_light, lv_color_hex(0xF5F5F5), 0);
    lv_obj_set_style_border_width(btn_light, theme == THEME_LIGHT ? 3 : 1, 0);
    lv_obj_set_style_border_color(btn_light, lv_color_hex(0x1976D2), 0);
    lv_obj_t *l1 = lv_label_create(btn_light);
    lv_label_set_text(l1, "浅色");
    lv_obj_set_style_text_font(l1, &cn_font_12, 0);
    lv_obj_set_style_text_color(l1, lv_color_hex(0x222222), 0);
    lv_obj_center(l1);
    lv_obj_add_event_cb(btn_light, [](lv_event_t*) {
        extern AppController app;
        app.setTheme(THEME_LIGHT);
        app.showThemePage();
    }, LV_EVENT_CLICKED, NULL);

    // 深色主题
    lv_obj_t *btn_dark = lv_btn_create(scr);
    lv_obj_set_size(btn_dark, 180, 40);
    lv_obj_set_pos(btn_dark, 30, 110);
    lv_obj_set_style_bg_color(btn_dark, lv_color_hex(0x333333), 0);
    lv_obj_set_style_border_width(btn_dark, theme == THEME_DARK ? 3 : 1, 0);
    lv_obj_set_style_border_color(btn_dark, lv_color_hex(0x64B5F6), 0);
    lv_obj_t *l2 = lv_label_create(btn_dark);
    lv_label_set_text(l2, "深色");
    lv_obj_set_style_text_font(l2, &cn_font_12, 0);
    lv_obj_set_style_text_color(l2, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(l2);
    lv_obj_add_event_cb(btn_dark, [](lv_event_t*) {
        extern AppController app;
        app.setTheme(THEME_DARK);
        app.showThemePage();
    }, LV_EVENT_CLICKED, NULL);

    // 预览
    lv_obj_t *prv = lv_obj_create(scr);
    lv_obj_set_size(prv, 180, 60);
    lv_obj_set_pos(prv, 30, 170);
    lv_obj_set_style_bg_color(prv, clr_card, 0);
    lv_obj_set_style_border_color(prv, clr_accent, 0);
    lv_obj_t *pt = lv_label_create(prv);
    lv_label_set_text(pt, "预览文字");
    lv_obj_set_style_text_font(pt, &cn_font_12, 0);
    lv_obj_set_style_text_color(pt, clr_text, 0);
    lv_obj_center(pt);

    // 返回
    lv_obj_t *btn_back = lv_btn_create(scr);
    lv_obj_set_size(btn_back, 180, 30);
    lv_obj_align(btn_back, LV_ALIGN_BOTTOM_MID, 0, -8);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x888888), 0);
    lv_obj_t *lbl_b = lv_label_create(btn_back);
    lv_label_set_text(lbl_b, "返回");
    lv_obj_set_style_text_font(lbl_b, &cn_font_12, 0);
    lv_obj_set_style_text_color(lbl_b, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(lbl_b);
    lv_obj_add_event_cb(btn_back, [](lv_event_t*) {
        extern AppController app;
        app.showSettings();
    }, LV_EVENT_CLICKED, NULL);

    lv_scr_load(scr);
}

// ==================== WiFi 选择页面 ====================
void AppController::showWiFiPage() {
    settingsEnterTime = millis();

    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, 240, 320);
    lv_obj_set_style_bg_color(scr, clr_bg, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "WiFi");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);
    lv_obj_set_style_text_color(title, clr_accent, 0);
    lv_obj_set_style_text_font(title, &cn_font_12, 0);

    // 当前连接状态
    lv_obj_t *status = lv_label_create(scr);
    if (WiFi.status() == WL_CONNECTED) {
        char buf[64];
        snprintf(buf, sizeof(buf), "已连接: %s", wifiMgr.getCurrentSSID());
        lv_label_set_text(status, buf);
        lv_obj_set_style_text_color(status, lv_color_hex(0x4CAF50), 0);
    } else {
        lv_label_set_text(status, "未连接");
        lv_obj_set_style_text_color(status, lv_color_hex(0xF44336), 0);
    }
    lv_obj_align(status, LV_ALIGN_TOP_MID, 0, 32);
    lv_obj_set_style_text_font(status, &lv_font_montserrat_12, 0);

    // 三个已知网络按钮
    const char *networks[3] = {"瞿庆光iPhone", "🍔 热点", "StudyIO"};
    uint32_t net_colors[3] = {0x1565C0, 0x2E7D32, 0x6A1B9A};

    for (int i = 0; i < WIFI_NETWORK_COUNT; i++) {
        lv_obj_t *btn = lv_btn_create(scr);
        lv_obj_set_size(btn, 200, 34);
        lv_obj_set_pos(btn, 20, 55 + i * 38);
        lv_obj_set_style_bg_color(btn, lv_color_hex(net_colors[i]), 0);

        // 标记当前连接
        bool isCur = (WiFi.status() == WL_CONNECTED &&
                     strcmp(wifiMgr.getCurrentSSID(), WIFI_NETWORKS[i].ssid) == 0);
        if (isCur) {
            lv_obj_set_style_border_width(btn, 2, 0);
            lv_obj_set_style_border_color(btn, lv_color_hex(0xFFD600), 0);
        }

        lv_obj_t *lbl = lv_label_create(btn);
        char buf[48];
        snprintf(buf, sizeof(buf), "%s%s", networks[i], isCur ? " *" : "");
        lv_label_set_text(lbl, buf);
        lv_obj_set_style_text_color(lbl, lv_color_hex(0xFFFFFF), 0);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, 0);
        lv_obj_center(lbl);

        // 点击连接
        lv_obj_add_event_cb(btn, [](lv_event_t *e) {
            int idx = (int)(uintptr_t)lv_event_get_user_data(e);
            if (idx >= 0 && idx < WIFI_NETWORK_COUNT) {
                WiFi.disconnect(true);
                WiFi.begin(WIFI_NETWORKS[idx].ssid, WIFI_NETWORKS[idx].password);
            }
            extern AppController app;
            app.showWiFiPage();
        }, LV_EVENT_CLICKED, (void*)(uintptr_t)i);
    }

    // 返回
    lv_obj_t *btn_back = lv_btn_create(scr);
    lv_obj_set_size(btn_back, 180, 30);
    lv_obj_align(btn_back, LV_ALIGN_BOTTOM_MID, 0, -8);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x888888), 0);
    lv_obj_t *lbl_b = lv_label_create(btn_back);
    lv_label_set_text(lbl_b, "返回");
    lv_obj_set_style_text_font(lbl_b, &cn_font_12, 0);
    lv_obj_set_style_text_color(lbl_b, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(lbl_b);
    lv_obj_add_event_cb(btn_back, [](lv_event_t*) {
        extern AppController app;
        app.showSettings();
    }, LV_EVENT_CLICKED, NULL);

    lv_scr_load(scr);
}