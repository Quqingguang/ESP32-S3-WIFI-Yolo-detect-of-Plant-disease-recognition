/*
 * wifi_manager.cpp - WiFi 连接管理器实现
 * 支持多 WiFi 自动扫描连接（按优先级）
 */

#include "wifi_manager.h"

WiFiManager::WiFiManager() 
    : initialized(false), wasConnected(false), 
      lastReconnectTime(0), scanStartTime(0), scanning(false),
      connectedCallback(nullptr) {
    currentSSID[0] = '\0';
}

WiFiManager::~WiFiManager() {
    WiFi.disconnect(true);
}

bool WiFiManager::begin() {
    Serial.println("\n[WiFi] === WiFi Manager Start ===");
    
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.onEvent(onWiFiEvent);
    
    // 自动扫描并连接
    scanAndConnect();
    
    initialized = true;
    return true;
}

bool WiFiManager::beginWithSSID(const char *ssid, const char *password) {
    if (!ssid || !password) return false;
    
    Serial.printf("[WiFi] Connecting to: %s\n", ssid);
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.onEvent(onWiFiEvent);
    
    connectToWiFi(ssid, password);
    
    initialized = true;
    return true;
}

void WiFiManager::scanAndConnect() {
    Serial.println("[WiFi] Scanning for known networks...");
    
    int n = WiFi.scanNetworks();
    Serial.printf("[WiFi] Scan complete: %d networks found\n", n);
    
    if (n == 0) {
        Serial.println("[WiFi] No networks found, will retry later");
        return;
    }
    
    // 按优先级查找已知网络
    for (int p = 0; p < WIFI_NETWORK_COUNT; p++) {
        for (int i = 0; i < n; i++) {
            String ssid = WiFi.SSID(i);
            for (int j = 0; j < WIFI_NETWORK_COUNT; j++) {
                if (ssid == WIFI_NETWORKS[j].ssid) {
                    // 找到最高优先级的网络
                    connectToWiFi(WIFI_NETWORKS[j].ssid, WIFI_NETWORKS[j].password);
                    WiFi.scanDelete();
                    return;
                }
            }
        }
    }
    
    Serial.println("[WiFi] No known networks found");
    WiFi.scanDelete();
}

void WiFiManager::connectToWiFi(const char *ssid, const char *password) {
    strncpy(currentSSID, ssid, sizeof(currentSSID) - 1);
    Serial.printf("[WiFi] Connecting to %s ... (async)\n", ssid);
    WiFi.begin(ssid, password);
}

void WiFiManager::update() {
    if (!initialized) return;
    
    // 检查连接状态
    if (WiFi.status() == WL_CONNECTED) {
        if (!wasConnected) {
            wasConnected = true;
            Serial.printf("[WiFi] Connected! SSID: %s, IP: %s\n", 
                         currentSSID, WiFi.localIP().toString().c_str());
            if (connectedCallback) {
                connectedCallback();
            }
        }
    } else {
        if (wasConnected) {
            wasConnected = false;
            Serial.println("[WiFi] Disconnected! Will retry...");
        }
        
        // 自动重连
        unsigned long now = millis();
        if (now - lastReconnectTime > WS_RECONNECT_INTERVAL_MS) {
            lastReconnectTime = now;
            if (currentSSID[0] != '\0') {
                Serial.printf("[WiFi] Reconnecting to %s...\n", currentSSID);
                WiFi.reconnect();
            }
        }
    }
}

bool WiFiManager::isConnected() {
    return (WiFi.status() == WL_CONNECTED);
}

IPAddress WiFiManager::getLocalIP() {
    return WiFi.localIP();
}

const char* WiFiManager::getLocalIPString() {
    static char ipStr[16];
    snprintf(ipStr, sizeof(ipStr), "%s", WiFi.localIP().toString().c_str());
    return ipStr;
}

void WiFiManager::onWiFiEvent(WiFiEvent_t event) {
    switch (event) {
        case ARDUINO_EVENT_WIFI_STA_GOT_IP:
            Serial.printf("[WiFi] Got IP: %s\n", WiFi.localIP().toString().c_str());
            break;
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            Serial.println("[WiFi] Disconnected from AP");
            break;
        default:
            break;
    }
}
