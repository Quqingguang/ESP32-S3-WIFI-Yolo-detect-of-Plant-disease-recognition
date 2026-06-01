SmartCamTFT — 项目简介（中/英双语）

中文简介：

SmartCamTFT 是一个基于 ESP32-S3 R8N16 的开源智能摄像头终端方案，集成 LCD 显示（TFT）、触摸交互、摄像头采集、离线/在线植物病害分类、语音交互与 SD 卡存储功能。项目目标是为农业现场、科研教学或创客项目提供一套可直接烧写到硬件、可扩展的参考实现。

主要特性：
- 摄像头采集（OV 系列），支持 JPEG 解码与实时预览
- LVGL 驱动的图形界面（多页面、触摸交互）
- YOLO 风格的远程/本地病害分类支持（通过 WebSocket 与推理服务交互）
- I2S 麦克风与扬声器支持的语音提示与简单语音识别
- SD 卡文件系统用于日志与媒体存储
- 电池监测、WiFi 多热点管理与 OTA 扩展性

适用场景：田间便携设备、教育演示、智能家居摄像头原型、研究样机。

贡献者指南（简要）：
1. 克隆仓库并使用 PlatformIO 编译：

```bash
git clone https://github.com/<你的用户名>/<仓库名>.git
cd Final3
platformio run
```

2. 上传固件到设备（串口或 OTA，视 boardconfig）：

3. 提交 PR：请在 feature 分支上工作并创建 Pull Request，描述变更、测试步骤与影响。

License：建议使用 MIT（如需我帮忙添加请确认）。


English Description:

SmartCamTFT is an open-source smart camera terminal based on ESP32-S3 R8N16. It integrates a TFT display with touch input, camera capture, offline/online plant disease classification, voice interaction, and SD storage. The project provides a ready-to-run reference implementation aimed for agricultural field use, educational demos, and maker experiments.

Key Features:
- Camera capture (OV series), JPEG decoding and real-time preview
- LVGL-driven GUI (multi-page, touch interactions)
- YOLO-style classification via WebSocket to inference service (remote or local)
- I2S microphone and speaker for voice prompts and simple speech recognition
- SD card storage for logs and media
- Battery monitoring, WiFi multi-AP management and OTA-friendly structure

Use Cases: portable field device, teaching/demo platform, smart home camera prototype, research/dev testbed.

Quick Start for Contributors:
1. Clone and build with PlatformIO:

```bash
git clone https://github.com/<your-username>/<repo-name>.git
cd Final3
platformio run
```

2. Flash firmware to device via serial or OTA (see board configuration).

3. Work on feature branches and open pull requests with descriptions and test steps.

License: MIT recommended. Tell me if you want me to add a `LICENSE` file.
