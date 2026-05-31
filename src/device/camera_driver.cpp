/*
 * camera_driver.cpp - OV5640 摄像头驱动实现
 * 所有摄像头配置参数（引脚、帧尺寸、方向等）均在 camera_driver.h 中定义
 */

#include "camera_driver.h"

CameraDriver* CameraDriver::instance = nullptr;

// 摄像头配置
static camera_config_t s_camera_config = {
    .pin_pwdn     = CAM_PWDN_GPIO,
    .pin_reset    = CAM_RESET_GPIO,
    .pin_xclk     = CAM_XCLK_GPIO,
    .pin_sscb_sda = CAM_SIOD_GPIO,
    .pin_sscb_scl = CAM_SIOC_GPIO,
    .pin_d7       = CAM_Y9_GPIO,
    .pin_d6       = CAM_Y8_GPIO,
    .pin_d5       = CAM_Y7_GPIO,
    .pin_d4       = CAM_Y6_GPIO,
    .pin_d3       = CAM_Y5_GPIO,
    .pin_d2       = CAM_Y4_GPIO,
    .pin_d1       = CAM_Y3_GPIO,
    .pin_d0       = CAM_Y2_GPIO,
    .pin_vsync    = CAM_VSYNC_GPIO,
    .pin_href     = CAM_HREF_GPIO,
    .pin_pclk     = CAM_PCLK_GPIO,
    .xclk_freq_hz = CAM_XCLK_FREQ,
    .ledc_timer   = LEDC_TIMER_0,
    .ledc_channel = LEDC_CHANNEL_0,
    .pixel_format = PIXFORMAT_JPEG,
    .frame_size   = CAM_FRAME_SIZE,
    .jpeg_quality = CAM_JPEG_QUALITY,
    .fb_count     = CAM_FB_COUNT,
    .grab_mode    = CAMERA_GRAB_WHEN_EMPTY
};

CameraDriver::CameraDriver() 
    : running(false), initialized(false), sensor(nullptr), 
      frameSize(CAM_FRAME_SIZE), jpegQuality(CAM_JPEG_QUALITY), 
      frameCallback(nullptr) {
    instance = this;
}

CameraDriver::~CameraDriver() {
    stopStreaming();
    if (sensor) {
        esp_camera_deinit();
    }
    if (instance == this) {
        instance = nullptr;
    }
}

bool CameraDriver::begin() {
    // 初始化摄像头
    esp_err_t err = esp_camera_init(&s_camera_config);
    if (err != ESP_OK) {
        Serial.printf("[Camera] Init failed: 0x%x\n", err);
        return false;
    }
    
    sensor = esp_camera_sensor_get();
    if (!sensor) {
        Serial.println("[Camera] Failed to get sensor");
        return false;
    }
    
    // 设置传感器参数（全部来自 camera_driver.h 的宏定义）
    sensor->set_framesize(sensor, frameSize);
    sensor->set_quality(sensor, jpegQuality);
    sensor->set_brightness(sensor, CAM_BRIGHTNESS);
    sensor->set_contrast(sensor, CAM_CONTRAST);
    sensor->set_saturation(sensor, CAM_SATURATION);
    sensor->set_sharpness(sensor, CAM_SHARPNESS);
    sensor->set_denoise(sensor, CAM_DENOISE);
    sensor->set_whitebal(sensor, CAM_WB_ENABLE);
    sensor->set_gain_ctrl(sensor, CAM_GAIN_CTRL);
    sensor->set_exposure_ctrl(sensor, CAM_EXPO_CTRL);
    sensor->set_hmirror(sensor, CAM_HMIRROR);
    sensor->set_vflip(sensor, CAM_VFLIP);
    sensor->set_agc_gain(sensor, CAM_AGC_GAIN);
    sensor->set_aec_value(sensor, CAM_AEC_VALUE);
    
    Serial.printf("[Camera] OV5640 init OK | hmirror=%d vflip=%d framesize=%d quality=%d\n",
                  CAM_HMIRROR, CAM_VFLIP, (int)CAM_FRAME_SIZE, CAM_JPEG_QUALITY);
    
    if (psramFound()) {
        Serial.println("[Camera] PSRAM found");
    }
    
    initialized = true;
    return true;
}

// 不再使用独立任务，改为轮询模式（由主循环调用 update）
bool CameraDriver::startStreaming() {
    if (!initialized) return false;
    running = true;
    Serial.println("[Camera] Streaming started (polling mode)");
    return true;
}

bool CameraDriver::stopStreaming() {
    running = false;
    return true;
}

// 由主循环调用：捕获一帧并调用回调
void CameraDriver::update() {
    if (!running || !initialized) return;
    
    camera_fb_t *fb = esp_camera_fb_get();
    if (fb) {
        if (frameCallback) {
            frameCallback(fb);
        }
        esp_camera_fb_return(fb);
    }
}

camera_fb_t* CameraDriver::capture() {
    if (!initialized) return nullptr;
    
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
        return nullptr;
    }
    return fb;
}

void CameraDriver::returnFrame(camera_fb_t *fb) {
    if (fb) {
        esp_camera_fb_return(fb);
    }
}

void CameraDriver::setFrameSize(framesize_t size) {
    frameSize = size;
    if (sensor) {
        sensor->set_framesize(sensor, size);
    }
}

void CameraDriver::setJpegQuality(uint8_t quality) {
    jpegQuality = quality;
    if (sensor) {
        sensor->set_quality(sensor, quality);
    }
}

bool CameraDriver::setBrightness(int level) {
    if (!sensor) return false;
    return sensor->set_brightness(sensor, level) == 0;
}

bool CameraDriver::setContrast(int level) {
    if (!sensor) return false;
    return sensor->set_contrast(sensor, level) == 0;
}

bool CameraDriver::setSaturation(int level) {
    if (!sensor) return false;
    return sensor->set_saturation(sensor, level) == 0;
}

bool CameraDriver::setEV(int level) {
    if (!sensor) return false;
    return sensor->set_ae_level(sensor, level) == 0;
}

bool CameraDriver::setWhiteBalance(bool enable) {
    if (!sensor) return false;
    return sensor->set_whitebal(sensor, enable ? 1 : 0) == 0;
}

bool CameraDriver::setAutoExposure(bool enable) {
    if (!sensor) return false;
    return sensor->set_exposure_ctrl(sensor, enable ? 1 : 0) == 0;
}
