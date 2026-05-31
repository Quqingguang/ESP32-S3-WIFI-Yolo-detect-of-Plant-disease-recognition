#ifndef UI_H
#define UI_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

extern lv_obj_t *ui_scr_main;
extern lv_obj_t *ui_cameraImg;
extern lv_obj_t *ui_statusLabel;
extern lv_obj_t *ui_resultLabel;
extern lv_obj_t *ui_menuBtns;

void ui_init(void);

#ifdef __cplusplus
}
#endif

#endif