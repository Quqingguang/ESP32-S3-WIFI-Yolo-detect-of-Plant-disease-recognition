/*
 * camera_driver.h - OV5640/OV3660 摄像头驱动
 * 
 * ⚠️ 所有摄像头相关配置（引脚、帧尺寸、质量等）均集中在此文件中，
 *    方便统一修改调试。
 * 
 * 轮询模式：在主循环中调用 update() 捕获帧
 */

#ifndef CAMERA_DRIVER_H
#define CAMERA_DRIVER_H

#include <Arduino.h>
#include "esp_camera.h"

// ==================== 摄像头引脚定义 ====================
// 修改引脚只需改这里
#define CAM_PWDN_GPIO    -1
#define CAM_RESET_GPIO   -1
#define CAM_XCLK_GPIO    15
#define CAM_SIOD_GPIO    4       // I2C SDA
#define CAM_SIOC_GPIO    5       // I2C SCL
#define CAM_Y9_GPIO      17
#define CAM_Y8_GPIO      18
#define CAM_Y7_GPIO      8
#define CAM_Y6_GPIO      19
#define CAM_Y5_GPIO      47
#define CAM_Y4_GPIO      45
#define CAM_Y3_GPIO      48
#define CAM_Y2_GPIO      20
#define CAM_VSYNC_GPIO   6
#define CAM_HREF_GPIO    7
#define CAM_PCLK_GPIO    16

// ==================== 摄像头参数配置 ====================
// 修改参数只需改这里
#define CAM_XCLK_FREQ       20000000           // XCLK 频率（Hz）
#define CAM_FRAME_SIZE      FRAMESIZE_HQVGA    // 帧尺寸（HQVGA=240x176）
#define CAM_JPEG_QUALITY    15                 // JPEG 质量 (0-63)，15 平衡画质与传输大小
#define CAM_FB_COUNT        2                  // 帧缓冲数量

// ==================== 图像方向设置 ====================
// OV5640 传感器方向修正：
//   hmirror=0, vflip=0  → 原始方向
//   hmirror=1, vflip=1  → 左转90°（相对于原始）
//   hmirror=0, vflip=1  → 旋转180°（再左转90°）
//   hmirror=1, vflip=0  → 水平镜像
// 根据实际安装方向调整以下值：
#define CAM_HMIRROR     1        // 水平镜像 (0=关闭, 1=开启)
#define CAM_VFLIP       0        // 垂直翻转 (0=关闭, 1=开启)

// ==================== 图像质量调节 ====================
#define CAM_BRIGHTNESS      0    // 亮度 (-2 ~ 2)
#define CAM_CONTRAST        0    // 对比度 (-2 ~ 2)
#define CAM_SATURATION      0    // 饱和度 (-2 ~ 2)
#define CAM_SHARPNESS       0    // 锐度 (-2 ~ 2, OV5640 支持)
#define CAM_DENOISE         1    // 降噪 (0=关闭, 1=开启, OV5640 支持)
#define CAM_AGC_GAIN        0    // 自动增益 (0=自动)
#define CAM_AEC_VALUE      300   // 自动曝光值

// ==================== 白平衡与曝光 ====================
#define CAM_WB_ENABLE       1    // 自动白平衡
#define CAM_GAIN_CTRL       1    // 增益控制
#define CAM_EXPO_CTRL       1    // 曝光控制

// 摄像头帧回调类型
typedef void (*CameraFrameCallback)(camera_fb_t *fb);

class CameraDriver {
public:
    CameraDriver();
    ~CameraDriver();

    bool begin();
    bool startStreaming();
    bool stopStreaming();
    camera_fb_t* capture();
    void returnFrame(camera_fb_t *fb);
    
    // 轮询更新（在 loop 中调用）
    void update();
    
    bool isRunning() { return running; }
    bool isInitialized() { return initialized; }
    
    // 设置帧回调
    void setFrameCallback(CameraFrameCallback cb) { frameCallback = cb; }
    
    // 获取帧大小和质量
    void setFrameSize(framesize_t size);
    void setJpegQuality(uint8_t quality);
    
    // 传感器控制
    bool setBrightness(int level);
    bool setContrast(int level);
    bool setSaturation(int level);
    bool setEV(int level);
    bool setWhiteBalance(bool enable);
    bool setAutoExposure(bool enable);
    
    // 获取传感器信息
    sensor_t* getSensor() { return sensor; }

    static CameraDriver* getInstance() { return instance; }

private:
    static CameraDriver* instance;
    bool running;
    bool initialized;
    sensor_t *sensor;
    framesize_t frameSize;
    uint8_t jpegQuality;
    CameraFrameCallback frameCallback;
};

#endif // CAMERA_DRIVER_H
