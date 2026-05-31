#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_COLOR_DEPTH 16
#define LV_HOR_RES_MAX 240
#define LV_VER_RES_MAX 320
#define LV_USE_PERF_MONITOR 1
#define LV_USE_LOG 0
#define LV_TICK_CUSTOM 1
#define LV_USE_USER_DATA 1

#define LV_MEM_CUSTOM 0
#define LV_MEM_SIZE (48U * 1024U)

#define LV_VDB_SIZE 0

#define LV_USE_BTN 1
#define LV_USE_LABEL 1
#define LV_USE_IMG 1
#define LV_USE_BTNMATRIX 1
#define LV_USE_ROLLER 1
#define LV_USE_SWITCH 1

#define LV_FONT_MONTSERRAT_12 1
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_16 1
// LV_FONT_SIMSUN_16_CJK is disabled, using custom mini font cn_font_12 (39KB)
#define LV_FONT_DEFAULT &lv_font_montserrat_14

#define LV_USE_GPU 0
#define LV_SPRENDERING 0

#endif