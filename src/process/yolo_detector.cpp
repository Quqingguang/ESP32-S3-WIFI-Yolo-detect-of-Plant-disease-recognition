/*
 * yolo_detector.cpp - 植物病虫害分类器实现
 */

#include "yolo_detector.h"
#include <ArduinoJson.h>

YoloDetector* YoloDetector::instance = nullptr;

YoloDetector::YoloDetector()
    : connected(false), busy(false), 
      lastSendTime(0), lastReconnectTry(0),
      serverPort(PC_WS_PORT), hasNewResult(false),
      resultCallback(nullptr)
{
    instance = this;
    memset(&lastResult, 0, sizeof(lastResult));
    memset(serverIp, 0, sizeof(serverIp));
    strncpy(serverIp, PC_HOST_IP, sizeof(serverIp) - 1);
    lastResult.class_id = -1;
    lastResult.valid = false;
}

YoloDetector::~YoloDetector() {
    webSocket.disconnect();
    if (instance == this) {
        instance = nullptr;
    }
}

bool YoloDetector::begin(const char *pcIp, uint16_t port) {
    if (pcIp) {
        strncpy(serverIp, pcIp, sizeof(serverIp) - 1);
    }
    serverPort = port;
    
    Serial.printf("[YOLO] Server: ws://%s:%d\n", serverIp, serverPort);
    
    webSocket.begin(serverIp, serverPort, "/");
    webSocket.onEvent(onWebSocketEvent);
    webSocket.setReconnectInterval(5000);
    webSocket.enableHeartbeat(30000, 10000, 3);
    
    Serial.println("[YOLO] Classifier initialized");
    return true;
}

void YoloDetector::update() {
    webSocket.loop();
}

bool YoloDetector::isConnected() {
    return connected;
}

bool YoloDetector::isBusy() {
    return busy;
}

bool YoloDetector::sendFrame(uint8_t *jpegData, size_t len) {
    if (!connected || busy || !jpegData || len == 0) {
        return false;
    }
    busy = true;
    lastSendTime = millis();
    webSocket.sendBIN(jpegData, len);
    return true;
}

ClassifyResult* YoloDetector::getLastResult() {
    if (hasNewResult) {
        hasNewResult = false;
        return &lastResult;
    }
    return nullptr;
}

const char* YoloDetector::getStatusText() {
    if (!connected) return "Classifier: No Server";
    if (busy) return "Identifying...";
    return "Classifier: Ready";
}

void YoloDetector::connectToServer() {
    Serial.printf("[YOLO] Connecting to ws://%s:%d...\n", serverIp, serverPort);
    webSocket.begin(serverIp, serverPort, "/");
}

void YoloDetector::onWebSocketEvent(WStype_t type, uint8_t *payload, size_t length) {
    if (!instance) return;
    
    switch (type) {
        case WStype_DISCONNECTED:
            if (instance->connected) {
                Serial.println("[YOLO] WebSocket disconnected");
            }
            instance->connected = false;
            break;
            
        case WStype_CONNECTED:
            Serial.println("[YOLO] WebSocket connected to PC server!");
            instance->connected = true;
            break;
            
        case WStype_TEXT:
            instance->handleMessage(payload, length);
            break;
            
        case WStype_BIN:
            // 不使用二进制回复
            break;
            
        case WStype_ERROR:
            Serial.println("[YOLO] WebSocket error");
            break;
            
        default:
            break;
    }
}

void YoloDetector::handleMessage(uint8_t *payload, size_t length) {
    // 标记不繁忙
    busy = false;
    hasNewResult = false;
    
    // 解析 JSON
    StaticJsonDocument<512> doc;
    DeserializationError error = deserializeJson(doc, payload, length);
    
    if (error) {
        Serial.printf("[YOLO] JSON parse error: %s\n", error.c_str());
        // 可选：设置无效结果
        lastResult.class_id = -1;
        lastResult.valid = false;
        strcpy(lastResult.class_name, "parse error");
        lastResult.confidence = 0.0f;
        hasNewResult = true;
        if (resultCallback) resultCallback(&lastResult);
        return;
    }
    
    // 提取分类结果
    int class_id = doc["class_id"] | -1;
    const char* class_name = doc["class_name"] | "unknown";
    float confidence = doc["confidence"] | 0.0f;
    
    lastResult.class_id = class_id;
    lastResult.confidence = confidence;
    lastResult.valid = (class_id != -1 && confidence > 0.3);   // 有效阈值可调
    strncpy(lastResult.class_name, class_name, sizeof(lastResult.class_name) - 1);
    lastResult.class_name[sizeof(lastResult.class_name) - 1] = '\0';
    
    hasNewResult = true;
    
    Serial.printf("[YOLO] Classification: %s (%.2f) [id=%d]\n", 
                  class_name, confidence, class_id);
    
    // 调用回调函数
    if (resultCallback) {
        resultCallback(&lastResult);
    }
}