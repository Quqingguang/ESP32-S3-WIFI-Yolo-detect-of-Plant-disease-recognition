#include "ui_events.h"
#include "app.h"

extern AppController app;

void ui_event_yolo_click(lv_event_t *e) {
    if (app.isYoloActive()) {
        app.stopYolo();
    } else {
        app.startYolo();
    }
}

void ui_event_voice_click(lv_event_t *e) {
    app.cycleVoiceMode();
}

void ui_event_setup_click(lv_event_t *e) {
    app.showSettings();
}