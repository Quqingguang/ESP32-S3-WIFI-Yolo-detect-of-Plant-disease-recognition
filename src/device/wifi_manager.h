/*
 * wifi_manager.h - WiFi 连接管理器
 * 支持多 WiFi 自动扫描连接，提供连接状态查询
 */

#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include "../include/wifi_config.h"

// WiFi 事件回调
typedef void (*WiFiConnectedCallback)();

class WiFiManager {
public:
    WiFiManager();
    ~WiFiManager();

    bool begin();
    bool beginWithSSID(const char *ssid, const char *password);
    void update();           // 在 loop 中调用，维持连接
    bool isConnected();
    IPAddress getLocalIP();
    const char* getLocalIPString();
    const char* getCurrentSSID() { return currentSSID; }
    
    void setConnectedCallback(WiFiConnectedCallback cb) { connectedCallback = cb; }
    
    // 扫描并连接已知 WiFi（按优先级）
    void scanAndConnect();

private:
    bool initialized;
    bool wasConnected;
    unsigned long lastReconnectTime;
    unsigned long scanStartTime;
    bool scanning;
    WiFiConnectedCallback connectedCallback;
    char currentSSID[32];
    
    void connectToWiFi(const char *ssid, const char *password);
    static void onWiFiEvent(WiFiEvent_t event);
};

#endif // WIFI_MANAGER_H
