@echo off
chcp 65001 >nul
title YOLO 检测器启动器 - SmartCamTFT

echo ========================================
echo   YOLO 检测器启动器
echo   SmartCamTFT - ESP32 + YOLOv8
echo ========================================
echo.

:: 检查 Python
where python >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo [错误] 未找到 Python！请先安装 Python 3.8+
    pause
    exit /b 1
)

:: 检查依赖
echo [检查] 正在检查依赖...
python -c "import serial" 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo [安装] 正在安装 pyserial...
    pip install pyserial
)
python -c "import ultralytics" 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo [安装] 正在安装 ultralytics...
    pip install ultralytics
)
python -c "import websockets" 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo [安装] 正在安装 websockets...
    pip install websockets
)
python -c "import cv2" 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo [安装] 正在安装 opencv-python...
    pip install opencv-python
)

echo [启动] 正在启动串口监听器...
echo.
echo 提示：当 ESP32 启动并连接 WiFi 后，将自动启动 YOLO 服务器
echo 按 Ctrl+C 可退出
echo.

:: 启动监听器（自动查找 ESP32 串口）
python yolo_launcher.py

:: 如果自动查找失败，提示手动指定
if %ERRORLEVEL% NEQ 0 (
    echo.
    echo 自动查找失败！可用串口列表：
    python yolo_launcher.py --list
    echo.
    set /p PORT="请输入 ESP32 的串口号 (如 COM6): "
    python yolo_launcher.py --port %PORT%
)

pause
