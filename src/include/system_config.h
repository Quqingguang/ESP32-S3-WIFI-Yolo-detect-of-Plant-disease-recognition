/*
 * system_config.h - 系统参数配置
 * 注意：摄像头配置已迁移至 src/device/camera_driver.h
 */

#ifndef SYSTEM_CONFIG_H
#define SYSTEM_CONFIG_H

// ==================== 摄像头配置（OV5640）====================
// 注意：以下配置已迁移至 src/device/camera_driver.h，
//       所有宏在 camera_driver.h 中统一定义，勿在此处重复。
//       如需修改摄像头参数，请编辑 camera_driver.h

// ==================== 语音识别配置 ====================
#define SR_ENABLE           true               // 启用语音识别
#define SR_COMMAND_COUNT    10                 // 命令词数量
#define SR_FRAME_SIZE       160                // 每帧采样数 (10ms @ 16kHz)

// ==================== 触摸配置 ====================
#define TOUCH_DEBOUNCE_MS   50                 // 触摸去抖时间
#define TOUCH_LONG_PRESS_MS 800                // 长按判定时间

// ==================== 电池配置 ====================
#define BAT_READ_INTERVAL_MS  60000            // 电池读取间隔 (1分钟)
#define BAT_LOW_THRESHOLD     20               // 低电量百分比阈值
#define BAT_ADC_ATTEN         ADC_11db         // ADC 衰减

// ==================== 系统任务配置 ====================
#define TASK_STACK_SIZE       8192             // 任务栈大小
#define TASK_PRIORITY_NORMAL  1                // 普通优先级
#define TASK_PRIORITY_HIGH    2                // 高优先级
#define TASK_PRIORITY_CRITICAL  3              // 关键优先级

// ==================== 调试配置 ====================
#define DEBUG_SERIAL_BAUD     115200
#define LOG_LEVEL_DEBUG       true             // 启用调试日志

#endif // SYSTEM_CONFIG_H

