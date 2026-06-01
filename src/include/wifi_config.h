/*
 * wifi_config.h - WiFi 网络配置
 * 多 WiFi 自动连接，优先级自动扫描
 */

#ifndef WIFI_CONFIG_H
#define WIFI_CONFIG_H

// ==================== WiFi 网络列表（按优先级从高到低）====================
// 系统启动时自动扫描，找到优先级最高的网络进行连接
typedef struct {
    const char *ssid;
    const char *password;
    uint8_t priority;  // 数字越小优先级越高
} WiFiNetwork;

#define WIFI_NETWORK_COUNT 3

static const WiFiNetwork WIFI_NETWORKS[WIFI_NETWORK_COUNT] = {
    { "瞿庆光的iPhone",  "qweasdzxc",          0 },  // 最高优先级
    { "🍔",              "18957157516Lqy",     1 },
    { "StudyIO",         "Creative@123456",    2 },
};

// ==================== PC 端（YOLO 服务器）配置 ====================
#define PC_HOST_IP      "192.168.5.151"   // ← PC 的 IP 地址
#define PC_WS_PORT      8765

// ==================== WiFi 连接超时 ====================
#define WIFI_TIMEOUT_MS     15000       // 15 秒连接超时
#define WIFI_RETRY_COUNT    3           // 重试次数

// ==================== WebSocket 配置 ====================
#define WS_RECONNECT_INTERVAL_MS  5000  // 断线重连间隔 5 秒
#define WS_SEND_TIMEOUT_MS        3000  // 发送超时 3 秒

#endif // WIFI_CONFIG_H
