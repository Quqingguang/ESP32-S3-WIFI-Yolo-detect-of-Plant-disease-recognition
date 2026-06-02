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
│   │   ├── audio_driver.h / .cpp           # 音频驱动（I2S MIC/扬声器 + MP3 播放 + 系统音效）
│   │   ├── audio_file_sdfat.h              # 自定义 SdFat 文件源（ESP8266Audio 接口兼容）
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

#### 📄/📂 `audio_driver.h` / `audio_driver.cpp` — I2S 音频驱动 + MP3 播放

**核心类**：`AudioDriver`

**硬件**：
- MIC: ICS43434 (数字 MEMS 麦克风, I2S 输出，引脚 DOUT=1)
- SPK: MAX98357 (I2S 输入, 3.2W D 类功放，引脚 DIN=2)
- MIC 和 SPK **共用 BCLK=41 和 LRC=42**，通过 I2S 端口切换规避冲突

**MP3 解码引擎**：
- **库**：ESP8266Audio (earlephilhower/ESP8266Audio@^1.9.7)
- **解码器**：`AudioGeneratorMP3` (基于 helix MP3 解码库)
- **I2S 输出**：`AudioOutputI2S` (配置 BCLK=41, LRC=42, DOUT=2, 单声道, 16-bit, 16kHz)
- **文件读取**：自定义 `AudioFileSourceSdFat`（见 `audio_file_sdfat.h`）

**文件源适配**（`audio_file_sdfat.h`）：  
由于项目使用 **SdFat 库**（非 Arduino FS），ESP8266Audio 自带的 `AudioFileSourceSDFat` 不兼容。  
创建了自定义 `AudioFileSourceSdFat` 类，继承自 `AudioFileSource`，内部使用 SdFat 的 `FatFile` 指针：
```cpp
class AudioFileSourceSdFat : public AudioFileSource {
    bool open(const char *path);          // 通过 FatFile::open() 打开
    uint32_t read(void *data, uint32_t len); // 通过 FatFile::read() 读取
    bool seek(int32_t pos, int dir);      // 支持 SEEK_SET/SEEK_CUR/SEEK_END
    bool close();                         // 关闭并释放 FatFile
    uint32_t getSize();                   // 返回 fileSize()
    uint32_t getPos();                    // 返回 curPosition()
};
```

**系统音效枚举**：
```cpp
typedef enum {
    SOUND_WELCOME,      // WELCOME.mp3 — 开机欢迎音效（延迟2秒播放）
    SOUND_OK,           // OK.mp3 — 识别到有效唤醒词，进入提问模式
    SOUND_BACK,         // BACK.mp3 — 退回空闲状态
    SOUND_BAD,          // BAD.mp3 — 测试指令
    SOUND_DONKNOW,      // DONKNOW.mp3 — 无法识别的指令
    SOUND_FAULE,        // FAULE.mp3 — 识别到指令但未找到有效对象
    SOUND_NOCONTECT,    // NOCONTECT.mp3 — WiFi 已连但 Python 未连接
    SOUND_NOWIFI,       // NOWIFI.mp3 — 未检测到有效 WiFi 连接
    SOUND_MAX
} SystemSound;
```

| 方法 | 功能 | 实现细节 |
|------|------|----------|
| `begin()` | 初始化音频系统 | 创建 `AudioOutputI2S`（设置引脚、增益50%）、`AudioFileSourceSdFat`、`AudioGeneratorMP3` |
| `startMic()` | 启动麦克风 | 切换 I2S 端口为 MIC 模式（RX），使能读取 |
| `stopMic()` | 停止麦克风 | 禁用 I2S 读取 |
| `readMicData(buffer, samples)` | 读取 MIC 音频数据 | 使用 `i2s_read()` 从 I2S 端口读取 PCM 数据 |
| `startSpeaker()` | 启动扬声器 | （当前未使用，由 ESP8266Audio 内部管理） |
| `stopSpeaker()` | 停止扬声器 | 禁用 I2S 写入 |
| `playData(data, samples)` | 播放音频数据 | （当前未使用） |
| `playTone(freq, duration_ms)` | 播放单音 | （当前禁用） |
| `playBeep()` | 播放提示音 | （当前禁用） |
| `startListening()` | 开始语音监听 | 标记 `listening=true`（录音功能因硬件冲突暂禁用） |
| `stopListening()` | 停止语音监听 | 停止 MIC，删除任务 |
| `speak(text)` | 简单 TTS 播报 | 仅在串口打印（TTS 功能暂禁用） |
| **`playFileFromSD(path)`** | **播放 MP3 文件** | **核心方法**：检查 SD 挂载→停止旧播放→通过 `AudioFileSourceSdFat` 打开→ `AudioGeneratorMP3::begin()` 解码→同步 `loop()` 直到播放完成 |
| **`playSystemSound(sound)`** | **播放系统音效** | 根据枚举索引播放 `/system/{NAME}.mp3` |
| **`playRecogResult(class_id, className)`** | **播放识别结果** | 播放 `/recog/{class_id}.mp3` 或 `/recog/{className}.mp3` |
| **`loadSoundMapping()`** | **加载音频映射表** | 读取 `/recog/mapping.json`（SdFat FatFile），打印日志 |
| `isPlaying()` | 查询播放状态 | 返回 `playing` 标志 |
| `stopAll()` | 停止所有音频活动 | 停止 MP3 解码器 + MIC + 扬声器，删除任务 |

**MP3 播放流程**（同步阻塞模式）：
```
playFileFromSD("/system/OK.mp3")
  → 检查 SD 卡挂载状态
  → 检查文件是否存在 (sdCard.exists())
  → audioSource->open(path)   // AudioFileSourceSdFat 打开 FatFile
  → audioGen->begin(source, out)  // 启动 helix MP3 解码
  → while (audioGen->isRunning()) {
        audioGen->loop();   // 解码并输出到 AudioOutputI2S
        delay(1);           // 让出 CPU
    }
  → 播放完成，关闭文件
```

**I2S 端口切换逻辑**：
- MIC 与 SPK 共用 BCLK(41) 和 LRC(42)，不能同时使用
- 切换 MIC 时：先卸载 SPK 的 I2S 驱动，再安装 MIC 的 I2S 驱动
- MP3 播放使用 ESP8266Audio 内部 I2S 管理（通过 `AudioOutputI2S`），无需手动配置 I2S

**SD 卡音频文件结构**：
```
/system/                   # 系统提示音效（8个 MP3 文件）
  WELCOME.mp3              # 开机欢迎
  OK.mp3                   # 确认/进入提问模式
  BACK.mp3                 # 退回空闲
  BAD.mp3                  # 测试指令
  DONKNOW.mp3              # 无法识别指令
  FAULE.mp3                # 识别失败（未找到对象）
  NOCONTECT.mp3            # Python 未连接
  NOWIFI.mp3               # 无 WiFi
/recog/                    # 病害识别播报（按 class_id 命名）
  mapping.json             # JSON 类别映射表 [{id, name, index}, ...]
  0.mp3                    # class_id=0 的播报语音
  1.mp3                    # class_id=1 的播报语音
  ...
```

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

这是整个项目的 **业务逻辑调度中心**，管理主界面显示、设置菜单、YOLO 分类触发、以及**三态状态机**。

##### 三态状态机

系统设计了三个运行模式，通过 `SystemState` 枚举管理：

```cpp
typedef enum {
    STATE_IDLE = 0,       // 空闲模式：开机默认，摄像头预览 + 系统设置
    STATE_QUESTION,       // 提问模式：语音唤醒后监听，检测指令后切换
    STATE_RECOGNIZE       // 识别模式：发送帧到 Python 进行 YOLO 分类
} SystemState;
```

**状态切换流程**：

```
开机 → STATE_IDLE
         │
         ├── 触摸进入设置 → 设置页面（30秒超时返回）
         │
         ├── 语音唤醒(onWakeWordDetected) → STATE_QUESTION
         │                                       │
         │                                       ├── 语音识别到"识别"/"这是什么" → STATE_RECOGNIZE
         │                                       │
         │                                       ├── 语音识别到"你好"/"帮助" → 显示指令
         │                                       │
         │                                       ├── 未知指令 → 播放 DONKNOW 音效
         │                                       │
         │                                       └── 30秒无活动超时 → 播放 BACK 音效 → STATE_IDLE
         │
         └── 识别按钮/语音触发(onRecognizeTriggered) → STATE_RECOGNIZE
                                                         │
                                                         ├── 10秒内收到 onRecognitionComplete → 播报结果
                                                         │   └── 30秒无活动 → 播放 BACK → STATE_IDLE
                                                         │
                                                         ├── 10秒超时(onRecognitionTimeout) → 播放 FAULE → STATE_IDLE
                                                         │
                                                         ├── WiFi 未连接 → 播放 NOWIFI 音效
                                                         │
                                                         └── Python 未连接 → 播放 NOCONTECT 音效
```

**状态机关键方法**：

| 方法 | 触发时机 | 功能 |
|------|----------|------|
| `setState(newState)` | 内部调用 | 切换状态，记录时间，更新状态栏和 UI 提示文字 |
| `resetActivityTimer()` | 触摸/语音活动 | 重置 `lastActivityTime`，防止超时误判 |
| `enterIdleState()` | 返回空闲 | 停止 YOLO，清除等待标志 |
| `enterQuestionState()` | 语音唤醒 | 确保摄像头运行，停止 YOLO，播放 OK 音效 |
| `enterRecognizeState()` | 识别触发 | 启动 YOLO，检查 WiFi/Python 连接状态，播放 NOCONTECT/NOWIFI |
| `onWakeWordDetected()` | 语音模块回调 | 空闲模式 → 进入提问模式 |
| `onRecognizeTriggered()` | 按钮/语音指令 | 非识别模式 → 进入识别模式 |
| `onQuestionResult(text)` | 语音识别结果 | 解析指令关键词，切换状态或播放音效 |
| `onRecognitionComplete(result)` | Python 返回结果 | 播放识别 MP3、更新 UI、语音播报 |
| `onRecognitionTimeout()` | 10秒超时 | 显示超时提示 |
| `onNoActivityTimeout()` | 30秒无操作 | 播放 BACK 音效，回到空闲 |

**`loop()` 中的状态机逻辑**：
```cpp
void AppController::loop() {
    uint32_t now = millis();
    switch (currentState) {
        case STATE_QUESTION:
            if (now - lastActivityTime > ACTIVITY_TIMEOUT_MS) {
                audio.playSystemSound(SOUND_BACK);
                setState(STATE_IDLE);
            }
            break;
        case STATE_RECOGNIZE:
            if (waitingForRecogResult) {
                if (now - stateEnterTime > RECOGNIZE_TIMEOUT_MS) {
                    audio.playSystemSound(SOUND_FAULE);
                    onRecognitionTimeout();
                    setState(STATE_IDLE);
                }
            } else {
                if (now - lastActivityTime > ACTIVITY_TIMEOUT_MS) {
                    audio.playSystemSound(SOUND_BACK);
                    setState(STATE_IDLE);
                }
            }
            break;
    }
}
```

##### 主要功能方法

| 方法 | 功能 | 实现细节 |
|------|------|----------|
| `setup()` | 应用初始化 | 获取 UI 控件指针，设置初始状态 `STATE_IDLE`，加载音频映射表，播放欢迎音效（延迟2秒） |
| `loop()` | 主循环 | LVGL 任务处理 → 状态机逻辑 → 识别结果处理 → Setup 超时处理 |
| `onCameraFrame(fb)` | 摄像头帧回调 | 显示到 LCD → 如果 YOLO 激活且间隔足够，发送帧到 Python |
| `onClassifyResult(result)` | 分类结果回调 | 更新 `currentResult`，设置 `hasNewResult` 标志 |
| `startYolo()` | 启动 YOLO | 连接 WebSocket，开始周期性发送帧 |
| `stopYolo()` | 停止 YOLO | 关闭 WebSocket 连接 |
| `cycleVoiceMode()` | 切换语音模式 | 0=静音, 1=语音播报（带60秒定时恢复） |
| `showSettings()` | 显示设置菜单 | 进入设置页面，记录进入时间用于超时 |
| `returnToMain()` | 返回主界面 | 关闭设置页面，恢复摄像头预览 |

##### 设置菜单（4个子页面）

| 页面 | 功能 | 内容 |
|------|------|------|
| **信息** (`showInfoPage`) | 系统信息 | SD 卡容量、WiFi IP、电池状态、堆内存、固件版本 |
| **SD 卡浏览** (`showSDExplorerPage`) | 文件管理 | 从缓存列出根目录文件，支持翻页查看 |
| **主题** (`showThemePage`) | 颜色主题 | 亮色/暗色切换，实时应用主题颜色 |
| **WiFi** (`showWiFiPage`) | 网络管理 | 显示当前连接状态，列出3个已知网络（从 `wifi_config.h` 读取 SSID 名称），点击切换 |


### 2.5 src/process/ 处理模块

#### 📄/📂 `speech_recognizer.h` / `speech_recognizer.cpp` — 语音识别模块

**核心类**：`SpeechRecognizer`

**职责**：从 I2S MIC 获取音频，提取 MFCC 特征，与预定义的唤醒词/指令模板进行 DTW 匹配，识别后回调。

**识别流程**：
```
AudioDriver::readMicData()
  → 能量检测（VAD，阈值 > 500）
  → 缓存音频片段（每帧256采样点）
  → 静音检测（连续100帧静音 = 语音结束）
  → MFCC 特征提取（12维 MFCC + 1维能量）
  → DTW 模板匹配（与预设的唤醒词/指令模板比较）
  → 回调通知结果
```

#### 📄/📂 `yolo_detector.h` / `yolo_detector.cpp` — YOLO 病害分类客户端

**核心类**：`YoloDetector`

**通信方式**：WebSocket Client → PC 端 WebSocket Server（Python YOLO 推理服务器）

**协议**：JSON 文本 + JPEG Base64 编码

| 命令 | 方向 | 数据格式 |
|------|------|----------|
| `{"cmd":"classify", "image":"<base64_jpeg>"}` | ESP → PC | 发送摄像头 JPEG 帧（Base64 编码） |
| `{"cmd":"result", "class_id":N, "class_name":"...", "confidence":0.XX}` | PC → ESP | 返回分类结果（ID / 名称 / 置信度） |

**连接流程**：
```
WiFi 已连接 → WebSocket connect to ws://192.168.5.151:8765
  → 发送认证: {"cmd":"hello", "device":"SmartCamTFT"}
  → 等待回复
  → 连接成功，可发送 classify 请求
```

**关键配置**：
```cpp
#define PC_HOST_IP      "192.168.5.151"
#define PC_WS_PORT      8765
#define IMAGE_QUALITY   15       // JPEG 压缩质量（越小越快）
#define SEND_INTERVAL   200      // 发送间隔 200ms
```


## 3. 驱动外设的详细方式

### 3.1 SPI 总线分时复用

LCD (ILI9341) 和 SD 卡共用物理 SPI 引脚，但通过不同 SPI 控制器和 CS 引脚实现分时复用：

| 外设 | SPI 控制器 | CS 引脚 | 使用库 |
|------|-----------|---------|--------|
| LCD | HSPI (VSPI) | GPIO10 | Adafruit_ILI9341 (硬件 SPI) |
| SD 卡 | FSPI (独立) | GPIO21 | SdFat (DEDICATED_SPI) |

**操作时序**：
```
LCD 操作时：保持 SD_CS=HIGH（SD 忽略 SPI）
SD 操作时：确保 LCD_CS=HIGH（LCD 忽略 SPI），同时 LCD 处于非 DMA 刷新状态
```

### 3.2 I2S 音频切换

MIC (ICS43434) 与 SPK (MAX98357) 共用 BCKL(41) 和 LRC(42)，使用不同的 data 引脚（DOUT=1 / DIN=2）。

**切换逻辑**：使用前需先卸载另一设备的 I2S 驱动 → 延迟 10ms → 安装目标设备的 I2S 驱动。

> **当前状态**：MP3 播放使用 ESP8266Audio 库（`AudioOutputI2S`），其内部管理 I2S 驱动，无需手动切换。MIC 录音功能因硬件冲突暂禁用。

### 3.3 摄像头帧处理流水线

```
OV5640 传感器 → esp32-camera 驱动 → JPEG 帧
  ├── → LCD 显示（TJpg_Decoder 解码绘制在 240×176 区域）
  ├── → YOLO 分类（Base64 编码 → WebSocket → Python 服务器）
  └── → SD 卡保存（可选，SdFat 写入 /photos/ 目录）
```

帧回调在 `main.cpp` 的 `onCameraFrame()` 中分发，帧率约 10-15 FPS（HQVGA, JPEG Q=15）。

### 3.4 LVGL 与摄像头叠加显示

屏幕分为三个区域：

```
+---------------------------+
| 状态栏 0-30px (LVGL 绘制) |
+---------------------------+
|                           |
| 摄像头画面 30-206px       |
| (TJpg_Decoder 显示 JPEG) |
|                           |
+---------------------------+
| 底部控件 206-320px        |
| (LVGL 绘制)              |
+---------------------------+
```

- 正常模式：`g_allowFullScreen=false`，LVGL 只绘制状态栏和底部区域
- 设置模式：`g_allowFullScreen=true`，LVGL 绘制全屏（会盖住摄像头画面）


## 4. 已实现的核心功能

### 4.1 摄像头预览
- OV5640 传感器驱动（HQVGA 240×176, JPEG Q=15）
- 实时帧率显示（状态栏 FPS）
- 支持亮度/对比度/饱和度/曝光等参数调节

### 4.2 YOLO 病害分类
- 通过 WebSocket 连接 PC 端 Python 服务器
- 摄像头 JPEG 帧 Base64 编码传输
- 显示分类结果（名称 + 置信度百分比）
- 多媒体播报（播放对应 MP3 + 语音播报文字）

### 4.3 语音交互（三态状态机）
- **空闲模式**：摄像头预览 + 系统设置
- **提问模式**：语音唤醒 → 监听语音指令
- **识别模式**：发送帧到 Python 分类 → 播报结果
- 30秒无操作自动超时退回空闲模式
- 10秒识别超时检测

### 4.4 MP3 音效播放
- 开机欢迎音效（延迟2秒播放）
- 8种系统提示音效（OK/BACK/DONKNOW/FAULE/NOWIFI/NOCONTECT 等）
- 按 class_id 播放识别结果播报
- 基于 ESP8266Audio 库 + helix MP3 解码器
- 自定义 SdFat 文件源适配

### 4.5 WiFi 多网络管理
- 预设 3 个已知网络，按优先级自动连接
- 断线自动重连（每10秒尝试，3次失败后重新扫描）
- 设置页面实时显示/切换 WiFi

### 4.6 触摸 UI
- FT6236 I2C 触摸（支持点击、拖动、长按手势）
- LVGL 驱动完整 GUI
- 4个设置子页面（信息、SD 浏览、主题、WiFi）
- 30秒设置页面超时自动返回

### 4.7 SD 卡存储
- 基于 SdFat 库（与 LCD 分时复用 SPI 总线）
- 文件缓存机制避免 SPI 冲突
- 支持保存摄像头照片到 `/photos/` 目录
- 读取 `/system/` 和 `/recog/` 目录下的 MP3 音频文件

### 4.8 电池检测
- ADC 读取电池电压
- 百分比计算（线性映射）
- 低电量阈值告警（<20%）

### 4.9 主题切换
- 亮色/暗色双主题
- 实时切换，无需重启


## 5. 依赖库与编译配置

### 5.1 PlatformIO 依赖库 (`platformio.ini`)

```ini
[env:esp32-s3-dev]
platform = espressif32
board = freenove_esp32_s3_wroom
framework = arduino

lib_deps =
    adafruit/Adafruit ILI9341@^1.6.3
    adafruit/Adafruit GFX Library@^1.12.6
    bodmer/TJpg_Decoder@^1.1.0
    bblanchon/ArduinoJson@^6.21.3
    lvgl/lvgl@^8.3.0
    greiman/SdFat@^2.2.2
    earlephilhower/ESP8266Audio@^1.9.7    # MP3 解码 + I2S 输出
    links2004/WebSockets@^2.7.3            # WebSocket 客户端（YOLO 通信）

lib_ldf_mode = deep
board_build.custom_stack_size = 32768
board_build.custom_heap_size = 16777216
```

### 5.2 硬件需求

| 组件 | 型号 | 数量 |
|------|------|------|
| 主控 | ESP32-S3 N16R8 (16MB Flash, 8MB PSRAM) | 1 |
| 屏幕 | ILI9341 320×240 SPI TFT | 1 |
| 摄像头 | OV5640 (500万像素, DVP 接口) | 1 |
| 麦克风 | ICS43434 (数字 MEMS, I2S 输出) | 1 |
| 功放 | MAX98357 (I2S 输入, 3.2W) | 1 |
| 扬声器 | 8Ω / 4Ω 3W 喇叭 | 1 |
| 触摸 | FT6236 (电容触摸, I2C) | 1 |
| SD 卡 | MicroSD (SPI 模式) | 1 |
| 电池 | 3.7V 锂电池 | 1 |

### 5.3 固件大小

编译输出：
- **Flash**: ~42.8% (1,345,705 bytes / 3,145,728 bytes)
- **RAM**: ~39.1% (128,016 bytes / 327,680 bytes)

### 5.4 开发环境

- **IDE**: PlatformIO (VS Code 扩展)
- **编译器**: xtensa-esp32s3-elf-gcc (8.4.0)
- **框架**: Arduino ESP32 (3.0.x)
- **LVGL**: 8.3.0

### 5.5 引脚占用汇总

| 功能 | 引脚 | 复用注意事项 |
|------|------|-------------|
| LCD SPI | MISO=13, MOSI=11, SCLK=12, CS=10, DC=9 | 与 SD 卡共用物理 SPI 线 |
| SD SPI | MISO=13, MOSI=11, SCLK=12, CS=21 | 独立 CS，独立 FSPI 控制器 |
| I2S Audio | BCLK=41, LRC=42, SPK_DIN=2, MIC_DOUT=1 | MIC/SPK 共用时钟 |
| I2C Touch | SDA=39, SCL=38 | 400kHz |
| Camera DVP | Y2-9, VSYNC, HREF, PCLK, XCLK, SIOD, SIOC | 16 条线 |
| Battery ADC | GPIO14 | 12-bit, 1.5V 参考 |



> **文档版本**: v2.0  
> **最后更新**: 2026年6月  
> **项目状态**: 开发中 (核心功能已完成)
