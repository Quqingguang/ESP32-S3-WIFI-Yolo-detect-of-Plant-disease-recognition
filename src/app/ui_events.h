#ifndef UI_EVENTS_H
#define UI_EVENTS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

void ui_event_yolo_click(lv_event_t *e);
void ui_event_voice_click(lv_event_t *e);
void ui_event_setup_click(lv_event_t *e);

#ifdef __cplusplus
}
#endif

#endif