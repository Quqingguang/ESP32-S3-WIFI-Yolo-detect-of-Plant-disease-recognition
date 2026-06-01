# SmartCamTFT — ESP32-S3 Smart Camera TFT Terminal
# SmartCamTFT — 基于 ESP32-S3 的智能摄像头终端

> An ESP32-S3 R8N16-based smart camera terminal with plant disease classification, voice interaction, SD storage, and WiFi connectivity.
> 基于 ESP32-S3 R8N16 的智能摄像头终端，支持植物病害分类、语音交互、SD 卡存储和 WiFi 联网。

---

## 目录

1. [文件结构总览](#1-文件结构总览)
2. [src 目录下每个文件的详细功能](#2-src-目录下每个文件的详细功能)
   - 2.1 [src/ 根目录](#21-src-根目录)
   - 2.2 [src/include/ 配置头文件](#22-srcinclude-配置头文件)
   - 2.3 [src/device/ 设备驱动层](#23-srcdevice-设备驱动层)
   - 2.4 [src/app/ 应用层](#24-srcapp-应用层)
   - 2.5 [src/process/ 处理模块](#25-srcprocess-处理模块)
3. [驱动外设的详细方式](#3-驱动外设的详细方式)
4. [已实现的核心功能](#4-已实现的核心功能)
5. [依赖库与编译配置](#5-依赖库与编译配置)

---

## 1. 文件结构总览

```
D:\ProDemo\Final3\
├── platformio.ini                          # PlatformIO 编译配置文件
├── .gitignore                              # Git 忽略规则
├── README.md                               # 本文件（项目文档）
│
├── lib/                                    # 📦 PlatformIO 管理的外部库
│   ├── espressif__esp32-camera/            # 摄像头驱动库（espressif 官方）
│   └── espressif__esp_jpeg/                # JPEG 编解码库
│
├── src/                                    # 📂 **核心源代码目录**
│   │
│   ├── main.cpp                            # ⭐ 主程序入口（系统初始化 + 主循环）
│   │
│   ├── include/                            # 🏗️ 配置与声明头文件
│   │   ├── pin_config.h                    # 硬件引脚定义（LCD/触摸/摄像头/音频/电池/SD卡）
│   │   ├── SmartCamTFT.h                   # 全局类型定义与外部变量声明
│   │   ├── system_config.h                 # 系统运行参数配置
│   │   ├── wifi_config.h                   # WiFi 网络列表与 YOLO 服务器配置
│   │   └── User_Setup.h                    # TFT_eSPI 库的板级配置
│   │
│   ├── device/                             # 💻 设备驱动层
│   │   ├── lcd_driver.h / .cpp             # LCD 驱动（ILI9341 + JPEG 显示 + LVGL 接口）
│   │   ├── touch_driver.h / .cpp           # 触摸驱动（FT6236 I2C 读取 + 手势识别）
│   │   ├── camera_driver.h / .cpp          # 摄像头驱动（OV2640 帧捕获 + 参数调节）
│   │   ├── audio_driver.h / .cpp           # 音频驱动（I2S MIC/扬声器 + 语音识别任务）
│   │   ├── battery_driver.h / .cpp         # 电池驱动（ADC 电压读取 + 百分比计算）
│   │   ├── sd_card_driver.h / .cpp         # SD 卡驱动（SdFat 独立 SPI + 文件缓存）
│   │   ├── wifi_manager.h / .cpp           # WiFi 管理器（多热点切换 + 断线重连）
│   │   ├── cn_font.h                       # 中文字体 LVGL 字体声明
│   │   └── cn_font.c                       # ⭐ 自定义字体数据（lv_font_conv 生成, 64KB）
│   │
│   ├── app/                                # 🎮 应用层（LVGL GUI + 业务逻辑）
│   │   ├── app.h / app.cpp                 # 应用控制器（主页面/设置页面管理 + 分类调度）
│   │   ├── ui.h / ui.cpp                   # LVGL 主界面 UI（布局 + 控件创建）
│   │   ├── ui_events.h / ui_events.cpp     # UI 事件回调（按钮点击处理）
│   │   ├── lv_conf.h                       # LVGL 库配置（色彩深度/字体/组件开关）
│   │   ├── lv_port_disp.h / .cpp           # LVGL 显示接口移植（disp_flush → LCD）
│   │   └── lv_port_indev.h / .cpp          # LVGL 输入设备接口移植（触摸→LVGL）
│   │
│   ├── process/                            # 🧠 处理模块（AI 推理 + 语音识别）
│   │   ├── speech_recognizer.h / .cpp      # 语音识别模块（MFCC 提取 + 模板匹配）
│   │   ├── yolo_detector.h / .cpp          # 病害分类客户端（WebSocket + JSON 通信）
│   │
│   └── font.ttf                            # 📌 自定义字体源文件（Noto Sans CJK SC）
│
├── mp3/                                    # 🔈 语音 TTS 音频文件（SD 卡用）
│   ├── recog/                              # 病害识别播报语音（43 个病害）
│   └── system/                             # 系统提示语音（欢迎/错误/超时等）
│
└── tools/                                  # 🔧 字体生成与辅助工具
    ├── gen_font.py                         # lv_font_conv 自动生成脚本
    ├── symbols_final.txt                   # 字体包含的最终字符集（262字符）
    ├── all_symbols.txt                     # 提取的全部字符记录
    └── check_font.py                       # 字体验证脚本
```

---

## 2. src 目录下每个文件的详细功能

### 2.1 src/ 根目录

#### 📄 `main.cpp` — 系统主入口

**职责**：系统的启动与主循环调度。

| 阶段 | 执行内容 | 关键函数/方法 |
|------|----------|---------------|
| **`setup()`** | ① 初始化串口(115200bps) → ② 初始化 LCD 显示引导 Logo → ③ 初始化 PSRAM → ④ 初始化 SD 卡(独立 SPI, 400kHz) → ⑤ 初始化摄像头(OV5640, HQVGA, JPEG Q=15) → ⑥ 初始化触摸(I2C, FT6236) → ⑦ 初始化音频(I2S, 16kHz) → ⑧ 初始 LVGL → ⑨ 设置摄像头帧回调 → ⑩ 连接 WiFi(多热点自动扫描) → ⑪ 初始化 YOLO 分类客户端 → ⑫ 显示引导进度条动画 → ⑬ 进入主界面 | `lcd.begin()`, `sdCard.begin()`, `camera.begin()`, `camera.setFrameCallback(onCameraFrame)`, `touch.begin()`, `audio.begin()`, `wifiMgr.begin()`, `yoloDetector.begin()`, `app.setup()` |
| **`loop()`** | ① `camera.update()` — 轮询摄像头捕获帧(触发回调) → ② `touch.update()` — 更新触摸状态 → ③ `wifiMgr.update()` — 维持 WiFi 连接 → ④ `yoloDetector.update()` — 维持 WebSocket 通信 → ⑤ `app.loop()` — 处理 LVGL 和业务逻辑 → ⑥ `delay(5)` — 让出 CPU | 所有模块的 `update()` 方法 |

**全局变量**：
```cpp
LCDDriver lcd;            // LCD 驱动对象
CameraDriver camera;      // 摄像头驱动对象
TouchDriver touch;        // 触摸驱动对象
AudioDriver audio;        // 音频驱动对象
BatteryDriver battery;    // 电池检测对象
SDCardDriver sdCard;      // SD 卡驱动对象
WiFiManager wifiMgr;      // WiFi 管理器对象
YoloDetector yoloDetector;// 病害分类客户端对象
AppController app;        // 应用控制器对象
SystemStatus sysStatus;   // 全局系统状态
bool g_allowFullScreen;   // 全屏刷新标志（供 LVGL 显示接口判断）
```

**关键回调**：`void onCameraFrame(camera_fb_t *fb)` — 摄像头每捕获一帧时调用，将帧路由到 LCD 显示和 YOLO 分类。

---

### 2.2 src/include/ 配置头文件

#### 📄 `pin_config.h` — 硬件引脚定义

**职责**：集中管理所有硬件外设的 GPIO 引脚编号。**修改硬件接线只需修改此文件**。

| 外设 | 通信协议 | 引脚定义 | 说明 |
|------|----------|----------|------|
| **LCD (ILI9341)** | SPI | `LCD_CS=10, LCD_DC=9, LCD_RST=-1, LCD_SCLK=12, LCD_MOSI=11, LCD_MISO=13, LCD_LED=-1` | 硬件 SPI (HSPI)，RST 和背光未接线 |
| **SD Card** | SPI (独立 FSPI) | `SD_CS=21` | 与 LCD 共用物理 SPI 引脚但使用独立 CS，分时复用 |
| **Touch (FT6236)** | I2C | `CTP_SDA=39, CTP_SCL=38, CTP_RST=-1, CTP_INT=40` | I2C 总线，中断引脚未使用（轮询模式） |
| **Speaker (MAX98357)** | I2S 输出 | `I2S_SPK_DIN=2, I2S_SPK_LRC=42, I2S_SPK_BCLK=41` | I2S 标准 3 线 |
| **MIC (ICS43434)** | I2S 输入 | `I2S_MIC_DOUT=1, I2S_MIC_LRC=42, I2S_MIC_BCLK=41` | 与扬声器共用 LRC 和 BCLK |
| **Camera (OV5640)** | DVP 8-bit | 见下方详细列表 | 16 条数据/控制线 |
| **Battery** | ADC | `BAT_LED=14` | 12-bit ADC 采样 |

**摄像头完整引脚**：
```
PWDN=-1, RESET=-1, XCLK=15, SIOD=4, SIOC=5,
Y9=17, Y8=18, Y7=8, Y6=19, Y5=47, Y4=45, Y3=48, Y2=20,
VSYNC=6, HREF=7, PCLK=16
```

**电池参数**：
- 满电电压: 1.8V (`BAT_FULL_VOLTAGE`)
- 空电电压: 1.0V (`BAT_EMPTY_VOLTAGE`)
- ADC 参考电压: 1.5V (`ADC_MAX_VOLTAGE`)
- ADC 分辨率: 12-bit, 4095 (`ADC_RESOLUTION`)

**I2S 配置**：
- 采样率: 16000Hz (`I2S_SAMPLE_RATE`)
- 位深: 16-bit (`I2S_BITS_PER_SAMPLE`)

---

#### 📄 `SmartCamTFT.h` — 全局类型定义与外部声明

**职责**：提供项目全局的数据类型、枚举常量、以及所有全局对象的外部引用声明。

```cpp
// 设备工作模式
enum AppMode {
    MODE_CAMERA = 0,   // 摄像头预览模式（默认）
    MODE_YOLO,         // 植物病害分类模式
    MODE_SETUP         // 设置菜单模式
};

// 系统状态结构体（由 main loop 定期更新）
struct SystemStatus {
    int batteryPercent;        // 电池电量百分比 0-100
    float batteryVoltage;      // 电池电压
    bool isCharging;           // 是否在充电
    bool sdMounted;            // SD 卡是否挂载
    bool wifiConnected;        // WiFi 是否已连接
    int freeHeap;              // 剩余堆内存(bytes)
    int fps;                   // 摄像头帧率
    AppMode currentMode;       // 当前工作模式
};
```

**外部变量声明**：
```cpp
extern LCDDriver lcd;
extern CameraDriver camera;
extern TouchDriver touch;
extern AudioDriver audio;
extern BatteryDriver battery;
extern SDCardDriver sdCard;
extern WiFiManager wifiMgr;
extern YoloDetector yoloDetector;
extern AppController app;
extern SystemStatus sysStatus;
extern bool g_allowFullScreen;
```

---

#### 📄 `system_config.h` — 系统运行参数

**职责**：定义系统运行时的各种参数常量。

| 参数宏 | 默认值 | 说明 |
|--------|--------|------|
| `TOUCH_DEBOUNCE_MS` | 50 | 触摸去抖时间 (ms) |
| `TOUCH_LONGPRESS_MS` | 800 | 长按判定时间 (ms) |
| `BATTERY_READ_INTERVAL_MS` | 60000 | 电池读取间隔 (ms) |
| `BATTERY_LOW_THRESHOLD` | 20 | 低电量阈值 (%) |
| `BATTERY_CRITICAL_THRESHOLD` | 10 | 严重低电量阈值 (%) |
| `SPEECH_ENABLE` | 1 | 语音识别使能 |
| `TASK_PRIORITY_AUDIO` | 5 | 音频处理任务优先级 |
| `TASK_PRIORITY_CAMERA` | 4 | 摄像头处理任务优先级 |
| `AUDIO_TASK_STACK_SIZE` | 4096 | 音频任务栈大小 (bytes) |
| `YOLO_FRAME_INTERVAL_MS` | 200 | YOLO 帧发送间隔 (ms) |
| `SERIAL_BAUD_RATE` | 115200 | 串口调试波特率 |

---

#### 📄 `wifi_config.h` — WiFi 和服务器配置

**职责**：定义 WiFi 网络列表、PC 端 YOLO 服务器 IP/端口、连接超时等参数。

```cpp
// WiFi 网络列表（按优先级从高到低）
#define WIFI_NETWORK_COUNT 3
static const WiFiNetwork WIFI_NETWORKS[WIFI_NETWORK_COUNT] = {
    { "瞿庆光的iPhone",  "qweasdzxc",          0 },  // 优先级最高
    { "🍔",              "18957157516Lqy",     1 },
    { "StudyIO",         "Creative@123456",    2 },
};

// PC 端 WebSocket 服务器地址
#define PC_HOST_IP      "192.168.1.6"    // PC 的 IP 地址
#define PC_WS_PORT      8765             // WebSocket 端口

// 连接参数
#define WIFI_TIMEOUT_MS          15000   // WiFi 连接超时 15 秒
#define WIFI_RETRY_COUNT         3       // 重试次数
#define WS_RECONNECT_INTERVAL_MS 5000    // WebSocket 断线重连间隔 5 秒
#define WS_SEND_TIMEOUT_MS       3000    // 发送超时 3 秒
```

---

#### 📄 `User_Setup.h` — TFT_eSPI 板级配置

**职责**：TFT_eSPI 库的硬件配置头文件。本项目仅做备选（实际使用 Adafruit_ILI9341）。

配置驱动 ILI9341，定义硬件 SPI 引脚与 `pin_config.h` 一致，设置屏幕旋转等参数。

---

### 2.3 src/device/ 设备驱动层

#### 📄/📂 `lcd_driver.h` / `lcd_driver.cpp` — ILI9341 LCD 驱动

**核心类**：`LCDDriver`

| 方法 | 功能 | 实现细节 |
|------|------|----------|
| `begin()` | 初始化 LCD | 调用 `Adafruit_ILI9341` 的 `begin()`，设置 SPI 频率 80MHz，清屏为黑色 |
| `displayJPG(const uint8_t *jpg, size_t len, int x, int y)` | 在指定位置显示 JPEG 图片 | 使用 `TJpg_Decoder` 的 `drawJpg()` 解码并绘制到 LCD |
| `displayCameraFrame(const uint8_t *jpg, size_t len)` | 显示摄像头 JPEG 帧（全屏 240×176，位置 0,30） | 调用 `displayJPG()` 在摄像头区域 (0,30) 显示 |
| `showBootScreen()` | 显示启动画面 | 显示品牌 Logo JPEG + 进度条动画（使用 `fillRect` 绘制矩形条） |
| `showProgressBar(int progress)` | 显示进度条 | 在屏幕底部绘制 0-100% 的彩色进度条 |
| `showSpinner()` | 显示旋转等待动画 | 在屏幕中央绘制旋转的弧线/圆点动画 |
| `pushPixels(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t *colors)` | 批量推送像素（LVGL 接口） | 调用 `drawRGBBitmap(x, y, colors, w, h)` |
| `drawRGBBitmap(int16_t x, int16_t y, const uint16_t *bitmap, int16_t w, int16_t h)` | 批量绘制 RGB 位图 | 封装 Adafruit_GFX 的 `drawRGBBitmap` |
| `setRotation(uint8_t r)` | 设置屏幕旋转方向 | 0=正常, 1=90°, 2=180°, 3=270° |

**LVGL 显示接口集成**：
- `pushPixels()` 被 `lv_port_disp.cpp` 中的 `disp_flush` 回调调用
- 全屏模式（`g_allowFullScreen=true`，设置页面时）：LVGL 能绘制屏幕任何位置
- 正常模式（`g_allowFullScreen=false`，主界面时）：LVGL 仅绘制状态栏(0-30)和底部区域(206-320)，中间摄像头区(30-206)由摄像头帧回调直接绘制

**私有成员**：
```cpp
Adafruit_ILI9341 tft;     // Adafruit ILI9341 驱动对象
bool initialized;          // 初始化标志
int bgColor;               // 背景色（RGB565）
```

---

#### 📄/📂 `touch_driver.h` / `touch_driver.cpp` — FT6236 触摸驱动

**核心类**：`TouchDriver`

| 方法 | 功能 | 实现细节 |
|------|------|----------|
| `begin(TwoWire *wire)` | 初始化触摸 | 调用 `Wire.begin(CTP_SDA, CTP_SCL)`，设置 I2C 频率 400kHz |
| `update()` | 更新触摸状态 | 通过 I2C 读取 FT6236 寄存器(0x02-0x06)，获取触摸点数和坐标 |
| `getEvent()` | 获取触摸事件 | 根据当前和历史触摸状态判断事件类型 |
| `isTouching()` | 是否正在触摸 | 返回 `touched` 标志 |
| `getPoint()` | 获取当前触摸点 | 返回 `currentPoint` 结构体 |
| `setCallback(cb)` | 设置触摸事件回调 | 注册 `TouchCallback` 回调函数 |

**数据结构**：
```cpp
typedef struct {
    uint16_t x;       // X 坐标
    uint16_t y;       // Y 坐标
    uint8_t id;       // 触摸点 ID
    uint8_t weight;   // 触摸权重
    uint8_t area;     // 触摸面积
} TouchPoint;

typedef enum {
    TOUCH_NONE = 0,      // 无触摸
    TOUCH_TAP,           // 点击（按下后 50ms-800ms 内释放）
    TOUCH_DRAG,          // 拖动（移动距离 > 10px）
    TOUCH_LONG_PRESS,    // 长按（> 800ms）
    TOUCH_RELEASE        // 释放
} TouchEventType;
```

**I2C 通信细节**：
- 设备地址：FT6236 默认 0x38
- 读取寄存器：`0x00`=触摸状态, `0x02`=触摸点1 X 高字节, `0x03`=触摸点1 X 低字节, `0x04`=触摸点1 Y 高字节, `0x05`=触摸点1 Y 低字节
- 配置寄存器：`0x41`=触摸阈值, `0x42`=采样率

**手势识别算法**：
1. `readRegisters()` — 从 I2C 读取原始触摸数据
2. `checkGesture()` — 分析触摸事件类型：
   - 从无触摸 → 有触摸：记录 `touchStartTime`
   - 触摸中且移动 > 10px：判定为 `TOUCH_DRAG`
   - 触摸持续 > 800ms：判定为 `TOUCH_LONG_PRESS`
   - 从有触摸 → 无触摸：判定为 `TOUCH_TAP` 或 `TOUCH_RELEASE`
3. 去抖处理：连续 3 次读取坐标相同才算有效

---

#### 📄/📂 `camera_driver.h` / `camera_driver.cpp` — OV5640 摄像头驱动

**核心类**：`CameraDriver`（单例模式）

| 方法 | 功能 | 实现细节 |
|------|------|----------|
| `begin()` | 初始化摄像头 | 配置 `esp32-camera` 的 `sensor_t` 结构体，配置引脚、帧尺寸(HQVGA)、JPEG 质量(15)、帧缓冲数(2)，调用 `esp_camera_init()` |
| `startStreaming()` | 启动流模式 | 设置帧回调，启用帧缓冲轮询 |
| `stopStreaming()` | 停止流模式 | 禁用帧回调，释放资源 |
| `capture()` | 捕获单帧 | 调用 `esp_camera_fb_get()` |
| `returnFrame(fb)` | 归还帧缓冲 | 调用 `esp_camera_fb_return(fb)` |
| `update()` | 轮询更新 | 捕获帧 → 如果注册了 `frameCallback` 则调用回调 |
| `setFrameSize(size)` | 设置帧尺寸 | `FRAMESIZE_QQVGA`(160x120) ~ `FRAMESIZE_SXGA`(1280x1024) |
| `setJpegQuality(q)` | 设置 JPEG 质量 | 0-63, 数值越小质量越高 |
| `setBrightness(level)` | 设置亮度 | -2 ~ 2 |
| `setContrast(level)` | 设置对比度 | -2 ~ 2 |
| `setSaturation(level)` | 设置饱和度 | -2 ~ 2 |
| `setEV(level)` | 设置曝光补偿 | -2 ~ 2 |
| `setWhiteBalance(enable)` | 自动白平衡开关 | |
| `setAutoExposure(enable)` | 自动曝光开关 | |

**摄像头参数配置（集中定义在头文件中）**：
```cpp
#define CAM_XCLK_FREQ       20000000
#define CAM_FRAME_SIZE      FRAMESIZE_HQVGA    // 240×176
#define CAM_JPEG_QUALITY    15
#define CAM_FB_COUNT        2
#define CAM_HMIRROR         1
#define CAM_VFLIP           0
#define CAM_BRIGHTNESS      0
#define CAM_CONTRAST        0
#define CAM_SATURATION      0
#define CAM_SHARPNESS       0
#define CAM_DENOISE         1
#define CAM_AGC_GAIN        0
#define CAM_AEC_VALUE       300
#define CAM_WB_ENABLE       1
#define CAM_GAIN_CTRL       1
#define CAM_EXPO_CTRL       1
```

**帧回调机制**：
```cpp
typedef void (*CameraFrameCallback)(camera_fb_t *fb);
void setFrameCallback(CameraFrameCallback cb);
```

- 回调在 `update()` 中触发
- 在 `main.cpp` 中注册 `onCameraFrame` → 路由到 `app.onCameraFrame()` → LCD 显示 + 可选 YOLO 分类

---

#### 📄/📂 `audio_driver.h` / `audio_driver.cpp` — I2S 音频驱动

**核心类**：`AudioDriver`

**硬件**：
- MIC: ICS43434 (数字 MEMS 麦克风, I2S 输出)
- SPK: MAX98357 (I2S 输入, 3.2W D 类功放)

| 方法 | 功能 | 实现细节 |
|------|------|----------|
| `begin()` | 初始化 I2S | 配置两路 I2S（MIC 为输入，SPK 为输出），共用 BCLK(41) 和 LRC(42) |
| `startMic()` | 启动麦克风 | 使能 I2S 读取，分配 DMA 缓冲区 |
| `stopMic()` | 停止麦克风 | 禁用 I2S 读取，释放 DMA |
| `readMicData(buffer, samples)` | 读取 MIC 音频数据 | 使用 `i2s_read()` 从 I2S 端口读取 PCM 数据 |
| `startSpeaker()` | 启动扬声器 | 使能 I2S 写入 |
| `stopSpeaker()` | 停止扬声器 | 禁用 I2S 写入 |
| `playData(data, samples)` | 播放音频数据 | 使用 `i2s_write()` 向 I2S 端口写入 PCM 数据 |
| `playTone(freq, duration_ms)` | 播放单音 | 生成指定频率的正弦波并播放 |
| `playBeep()` | 播放提示音 | 播放 1kHz 方波，时长 100ms |
| `startListening()` | 开始语音监听 | 创建 `audioProcessingTask` FreeRTOS 任务 |
| `stopListening()` | 停止语音监听 | 删除任务 |
| `speak(text)` | 简单 TTS 播报 | 根据文本内容生成对应频率的提示音序列 |

**I2S 配置细节**：
```cpp
void configureMicI2S() {
    // I2S 配置为从机接收模式
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
        .sample_rate = I2S_SAMPLE_RATE,     // 16000
        .bits_per_sample = I2S_BITS_PER_SAMPLE, // 16
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 4,
        .dma_buf_len = 256,
    };
}

void configureSpkI2S() {
    // I2S 配置为主机发送模式
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate = I2S_SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 4,
        .dma_buf_len = 256,
    };
}
```

**音频处理任务**：
- 在 `audioProcessingTask()` 中循环读取 MIC 数据
- 检测到语音活动（能量 > 阈值）后，将音频数据传给 `SpeechRecognizer`
- 识别结果通过 `SpeechResultCallback` 回调返回

---

#### 📄/📂 `battery_driver.h` / `battery_driver.cpp` — 电池电量检测

**核心类**：`BatteryDriver`

| 方法 | 功能 | 实现细节 |
|------|------|----------|
| `begin()` | 初始化电池检测 | 配置 ADC 引脚(GPIO14)，设置 ADC 衰减 |
| `getPercentage()` | 获取电量百分比 | 返回 `percentage` 成员 |
| `getVoltage()` | 获取电池电压 | 返回 `voltage` 成员 |
| `update()` | 更新电量数据 | 读取 ADC → 计算电压 → 映射百分比（每 60 秒一次） |
| `isCharging()` | 是否充电中 | 通过电压变化率判断 |
| `isLow()` | 是否低电量 | `< 20%` |
| `isCritical()` | 是否严重低电量 | `< 10%` |

**电压/百分比映射**：
```cpp
float calculateVoltage(int adcValue) {
    // ADC 值(0-4095) → 电压(0-1.5V) → 实际电池电压(分压后满电1.8V)
    return (adcValue / (float)ADC_RESOLUTION) * ADC_MAX_VOLTAGE;
}

int calculatePercentage(float voltage) {
    // 线性映射: 空电电压(1.0V) → 0%, 满电电压(1.8V) → 100%
    if (voltage >= BAT_FULL_VOLTAGE) return 100;
    if (voltage <= BAT_EMPTY_VOLTAGE) return 0;
    return (int)((voltage - BAT_EMPTY_VOLTAGE) / (BAT_FULL_VOLTAGE - BAT_EMPTY_VOLTAGE) * 100);
}
```

---

#### 📄/📂 `sd_card_driver.h` / `sd_card_driver.cpp` — SD 卡驱动

**核心类**：`SDCardDriver`

**SPI 总线策略**：与 LCD 共用物理 SPI 引脚(SCLK=12, MOSI=11, MISO=13)，但使用**独立 FSPI 控制器**和**独立 CS 引脚(21)**，通过 `DEDICATED_SPI` 模式分时复用。

| 方法 | 功能 | 实现细节 |
|------|------|----------|
| `begin()` | 初始化 SD 卡 | ① 释放引脚 → ② LCD CS 拉高(释放 SPI) → ③ 80 时钟脉冲唤醒 SD 卡 → ④ 初始化 FSPI 总线(400kHz) → ⑤ `sdFat.begin()` → ⑥ 如果失败重试 250kHz → ⑦ `refreshCache()` |
| `openFile(path, mode)` | 打开文件 | 支持 "r", "w", "a", "r+" 模式 |
| `writeFile(path, data, len)` | 写入文件 | 覆盖写入 |
| `appendFile(path, data, len)` | 追加文件 | 追加到文件末尾 |
| `deleteFile(path)` | 删除文件 | 调用 `sdFat.remove()` |
| `exists(path)` | 检查文件存在 | |
| `createDir(path)` | 创建目录 | |
| `removeDir(path)` | 删除目录 | |
| `totalBytes()` | 总容量 | `sectorCount() * 512` |
| `usedBytes()` | 已用容量 | `(totalClusters - freeClusters) * bytesPerCluster` |
| `freeBytes()` | 剩余容量 | `totalBytes() - usedBytes()` |
| `saveJPG(filename, jpgData, len)` | 保存 JPEG 照片 | 自动创建 `/photos/` 目录 |
| `listDir(path)` | 列举目录内容 | 返回格式化字符串 "文件名 (大小bytes)\\n" |
| `refreshCache()` | 刷新文件缓存 | 调用 `listDir("/")` 并存入 `sdFileListCache` |
| `getCachedFileList()` | 获取缓存文件列表 | 返回 `sdFileListCache` 字符串 |
| `printInfo()` | 打印 SD 卡信息到串口 | CID/CSD 信息、容量、卡类型 |

**缓存机制**（避免 SPI 总线冲突）：
- `begin()` 成功后立即 `refreshCache()` 缓存根目录文件列表
- 设置页面的 SD 卡浏览调用 `getCachedFileList()` 获取缓存，**不触发 SPI 操作**
- 如需最新数据，需在非 LVGL 刷新时段手动调用 `refreshCache()`

---

#### 📄/📂 `wifi_manager.h` / `wifi_manager.cpp` — WiFi 连接管理器

**核心类**：`WiFiManager`

| 方法 | 功能 | 实现细节 |
|------|------|----------|
| `begin()` | 初始化 WiFi | 调用 `WiFi.mode(WIFI_STA)`，启动自动扫描连接 |
| `beginWithSSID(ssid, pass)` | 指定网络连接 | 直接连接指定 SSID |
| `update()` | 维持连接 | 检查连接状态，断线自动重连 |
| `isConnected()` | 是否已连接 | 返回 `WiFi.status() == WL_CONNECTED` |
| `getLocalIP()` | 获取 IP 地址 | |
| `getLocalIPString()` | 获取 IP 字符串 | |
| `getCurrentSSID()` | 获取当前 SSID | |
| `setConnectedCallback(cb)` | 设置连接成功回调 | 在连接成功时触发 |
| `scanAndConnect()` | 扫描并连接 | 扫描所有可用网络 → 按 `WIFI_NETWORKS` 优先级匹配 → 连接最高优先级网络 |

**断线重连逻辑**：
1. `update()` 每轮检查 `WiFi.status()`
2. 发现断线 → 每 10 秒尝试重连一次
3. 重连失败 3 次 → 重新 `scanAndConnect()` 扫描

**WiFi 事件处理**：
```cpp
static void onWiFiEvent(WiFiEvent_t event) {
    switch(event) {
        case SYSTEM_EVENT_STA_GOT_IP:   // IP 获取成功
        case SYSTEM_EVENT_STA_DISCONNECTED:  // 断线
        // ...
    }
}
```

---

#### 📄 `cn_font.h` / `cn_font.c` — LVGL 自定义中英文字体

**职责**：使用 `lv_font_conv` 工具从字体源文件 (`font.ttf`) 生成的 LVGL 格式字体，包含项目中所有需要用到的中英文和符号字符。

**生成方式**：`tools/gen_font.py` 自动扫描源码中所有使用到的字符，调用 `lv_font_conv` 生成。

**规格参数**：
- **字体源**：Noto Sans CJK SC（字体文件 `font.ttf`）
- **字号**：12px
- **BPP**：1（单色位图，最小体积）
- **文件大小**：63 KB（原 SimSun 16×16 点阵为 1MB+）
- **包含字符**：262 个字符
  - 中文汉字 167 个（"三上不个中主二互交件位使保信值..."等）
  - 英文大写 A-Z（26个）
  - 英文小写 a-z（26个）
  - 数字 0-9（10个）
  - 常用符号：`.,:()%+-*/!` 等
- **LVGL 变量名**：`cn_font_12`（与 `cn_font.h` 中的 `extern lv_font_t cn_font_12;` 匹配）
- **字高**：`line_height = 14`，`base_line = 3`

**使用方式**：在 UI 代码中通过 `&cn_font_12` 引用，如：
```cpp
lv_obj_set_style_text_font(lbl_yolo, &cn_font_12, 0);
```

**字符覆盖检查**：包含 "SD"、"WiFi"、"FPS"、"Bat"、"ON"、"OFF" 等所有状态栏用到的字母组合，不会出现方框。

---

### 2.4 src/app/ 应用层

#### 📄/📂 `app.h` / `app.cpp` — 应用控制器

**核心类**：`AppController`

这是整个项目的**