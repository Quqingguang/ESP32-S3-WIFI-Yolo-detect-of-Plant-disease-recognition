#include "ui.h"
#include "ui_events.h"
#include "../device/cn_font.h"

lv_obj_t *ui_scr_main;
lv_obj_t *ui_cameraImg;
lv_obj_t *ui_statusLabel;
lv_obj_t *ui_resultLabel;
lv_obj_t *ui_menuBtns;

static lv_obj_t *btn_yolo = NULL;
static lv_obj_t *btn_voice = NULL;
static lv_obj_t *btn_setup = NULL;

// 浅色主题颜色
#define CLR_BG      lv_color_hex(0xF5F5F5)  // 浅灰白背景
#define CLR_STATUS  lv_color_hex(0xE0E0E0)  // 状态栏浅灰背景
#define CLR_STATUS_TXT lv_color_hex(0x333333) // 深灰文字
#define CLR_BTN     lv_color_hex(0x2196F3)  // Material Blue
#define CLR_BTN_TXT lv_color_hex(0xFFFFFF)  // 按钮白色文字
#define CLR_RESULT  lv_color_hex(0xE91E63)  // 结果颜色，醒目粉红
#define CLR_CAM_BG  lv_color_hex(0x333333)  // 摄像头区域深色背景

static void disable_scroll(lv_obj_t *obj) {
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_ELASTIC);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_MOMENTUM);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_ONE);
}

void ui_init(void) {
    ui_scr_main = lv_obj_create(NULL);
    lv_obj_set_size(ui_scr_main, 240, 320);
    lv_obj_set_style_bg_color(ui_scr_main, CLR_BG, 0);
    disable_scroll(ui_scr_main);

    // 摄像头区域占位控件（透明不可交互）
    ui_cameraImg = lv_obj_create(ui_scr_main);
    lv_obj_set_pos(ui_cameraImg, 0, 30);
    lv_obj_set_size(ui_cameraImg, 240, 176);
    lv_obj_set_style_bg_color(ui_cameraImg, CLR_CAM_BG, 0);
    lv_obj_set_style_border_width(ui_cameraImg, 0, 0);
    lv_obj_clear_flag(ui_cameraImg, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(ui_cameraImg, LV_OBJ_FLAG_SCROLLABLE);
    disable_scroll(ui_cameraImg);

    // 状态栏标签（FPS / 电池等信息显示在上方）
    ui_statusLabel = lv_label_create(ui_scr_main);
    lv_obj_set_pos(ui_statusLabel, 0, 0);
    lv_obj_set_size(ui_statusLabel, 240, 30);
    lv_label_set_text(ui_statusLabel, "启动中...");
    lv_obj_set_style_text_color(ui_statusLabel, CLR_STATUS_TXT, 0);
    lv_obj_set_style_bg_color(ui_statusLabel, CLR_STATUS, 0);
    lv_obj_set_style_bg_opa(ui_statusLabel, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_left(ui_statusLabel, 8, 0);
    lv_obj_set_style_pad_top(ui_statusLabel, 6, 0);
    lv_obj_set_style_text_font(ui_statusLabel, &lv_font_montserrat_12, 0);
    disable_scroll(ui_statusLabel);

        // YOLO 按钮
    btn_yolo = lv_btn_create(ui_scr_main);
    lv_obj_set_pos(btn_yolo, 15, 218);
    lv_obj_set_size(btn_yolo, 65, 35);
    lv_obj_set_style_bg_color(btn_yolo, CLR_BTN, 0);
    lv_obj_set_style_shadow_width(btn_yolo, 4, 0);
    lv_obj_set_style_shadow_color(btn_yolo, lv_color_hex(0xBBBBBB), 0);
    lv_obj_t *lbl_yolo = lv_label_create(btn_yolo);
    lv_label_set_text(lbl_yolo, "分类");  // 原: YOLO
    lv_obj_set_style_text_font(lbl_yolo, &cn_font_12, 0);
    lv_obj_set_style_text_color(lbl_yolo, CLR_BTN_TXT, 0);
    lv_obj_center(lbl_yolo);
    lv_obj_add_event_cb(btn_yolo, ui_event_yolo_click, LV_EVENT_CLICKED, NULL);
    disable_scroll(btn_yolo);

    // Voice 按钮
    btn_voice = lv_btn_create(ui_scr_main);
    lv_obj_set_pos(btn_voice, 87, 218);
    lv_obj_set_size(btn_voice, 65, 35);
    lv_obj_set_style_bg_color(btn_voice, CLR_BTN, 0);
    lv_obj_set_style_shadow_width(btn_voice, 4, 0);
    lv_obj_set_style_shadow_color(btn_voice, lv_color_hex(0xBBBBBB), 0);
    lv_obj_t *lbl_voice = lv_label_create(btn_voice);
    lv_label_set_text(lbl_voice, "语音");  // 原: Voice
    lv_obj_set_style_text_font(lbl_voice, &cn_font_12, 0);
    lv_obj_set_style_text_color(lbl_voice, CLR_BTN_TXT, 0);
    lv_obj_center(lbl_voice);
    lv_obj_add_event_cb(btn_voice, ui_event_voice_click, LV_EVENT_CLICKED, NULL);
    disable_scroll(btn_voice);

    // Setup 按钮
    btn_setup = lv_btn_create(ui_scr_main);
    lv_obj_set_pos(btn_setup, 159, 218);
    lv_obj_set_size(btn_setup, 65, 35);
    lv_obj_set_style_bg_color(btn_setup, CLR_BTN, 0);
    lv_obj_set_style_shadow_width(btn_setup, 4, 0);
    lv_obj_set_style_shadow_color(btn_setup, lv_color_hex(0xBBBBBB), 0);
    lv_obj_t *lbl_setup = lv_label_create(btn_setup);
    lv_label_set_text(lbl_setup, "设置");  // 原: Setup
    lv_obj_set_style_text_font(lbl_setup, &cn_font_12, 0);
    lv_obj_set_style_text_color(lbl_setup, CLR_BTN_TXT, 0);
    lv_obj_center(lbl_setup);
    lv_obj_add_event_cb(btn_setup, ui_event_setup_click, LV_EVENT_CLICKED, NULL);
    disable_scroll(btn_setup);

    // 结果标签
    ui_resultLabel = lv_label_create(ui_scr_main);
    lv_obj_set_pos(ui_resultLabel, 5, 280);
    lv_obj_set_size(ui_resultLabel, 230, 35);
    lv_label_set_text(ui_resultLabel, "");
    lv_obj_set_style_text_color(ui_resultLabel, CLR_RESULT, 0);
    lv_obj_set_style_text_align(ui_resultLabel, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(ui_resultLabel, &lv_font_montserrat_14, 0);
    disable_scroll(ui_resultLabel);

    // 兼容保留
    ui_menuBtns = ui_scr_main;

    lv_scr_load(ui_scr_main);
}