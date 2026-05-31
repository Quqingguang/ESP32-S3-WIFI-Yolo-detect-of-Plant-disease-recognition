/*
 * yolo_detector.h - 植物病虫害分类器（通过 WebSocket 连接 PC）
 * 
 * ESP32 作为 WebSocket 客户端：
 * 1. 拍摄 JPEG 帧
 * 2. 通过 WebSocket 发送给 PC
 * 3. PC 运行分类模型，返回病害类别和置信度（JSON）
 * 4. ESP32 在 LCD 上显示识别结果
 */

#ifndef YOLO_DETECTOR_H
#define YOLO_DETECTOR_H

#include <Arduino.h>
#include <WebSocketsClient.h>
#include "../include/wifi_config.h"

// 分类结果结构（替代原目标检测结构）
typedef struct {
    int class_id;                // -1 表示未知，0~37 表示病害类别
    char class_name[64];         // 类别名称（英文）
    float confidence;            // 置信度 0~1
    bool valid;                  // 是否有效（class_id != -1 且 confidence > 阈值）
} ClassifyResult;

// 结果回调函数类型
typedef void (*ClassifyResultCallback)(ClassifyResult *result);

class YoloDetector {
public:
    YoloDetector();
    ~YoloDetector();

    // 初始化 WebSocket 连接（使用 wifi_config.h 中的 PC_HOST_IP 和 PC_WS_PORT）
    bool begin(const char *pcIp = PC_HOST_IP, uint16_t port = PC_WS_PORT);
    
    // 必须在主 loop 中调用，维持 WebSocket 连接
    void update();
    
    // 连接状态
    bool isConnected();
    
    // 是否正在等待 PC 回复（繁忙）
    bool isBusy();
    
    // 发送一帧 JPEG 进行识别
    bool sendFrame(uint8_t *jpegData, size_t len);
    
    // 设置结果回调（可选）
    void setResultCallback(ClassifyResultCallback cb) { resultCallback = cb; }
    
    // 获取最新识别结果（调用后自动清除 new 标志）
    ClassifyResult* getLastResult();
    
    // 获取连接状态文本（用于显示）
    const char* getStatusText();

private:
    WebSocketsClient webSocket;
    bool connected;
    bool busy;                      // 正在等待 PC 回复
    unsigned long lastSendTime;
    unsigned long lastReconnectTry;
    char serverIp[16];
    uint16_t serverPort;
    
    ClassifyResult lastResult;      // 最新识别结果
    bool hasNewResult;              // 是否有新结果未读取
    
    ClassifyResultCallback resultCallback;
    
    // WebSocket 事件处理（静态，通过 instance 调用非静态方法）
    static void onWebSocketEvent(WStype_t type, uint8_t *payload, size_t length);
    static YoloDetector* instance;
    
    void handleMessage(uint8_t *payload, size_t length);
    void connectToServer();
};

#endif // YOLO_DETECTOR_H