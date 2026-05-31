"""
yolo_launcher.py - PC 端串口监听 + YOLO 服务器自动启动器

功能：
  1. 监听 ESP32 所在串口（自动发现或手动指定）
  2. 收到 "CMD:START_YOLO_SERVER" 指令后自动启动 main.py
  3. main.py 关闭后自动重启（可配置）

使用方法：
  # 自动查找 ESP32 串口
  python yolo_launcher.py

  # 手动指定串口
  python yolo_launcher.py --port COM6

  # 指定 ESP32 的波特率（默认 115200）
  python yolo_launcher.py --baud 115200

依赖安装：
  pip install pyserial
"""

import serial
import serial.tools.list_ports
import subprocess
import sys
import os
import time
import threading
import argparse
import signal

# ==================== 配置 ====================
DEFAULT_BAUD = 115200
YOLO_SCRIPT = "main.py"  # 与 yolo_launcher.py 同目录

# ==================== 全局状态 ====================
yolo_process = None
running = True


def find_esp32_port():
    """自动查找 ESP32 串口（通过 USB 转串口芯片特征）"""
    ports = serial.tools.list_ports.comports()
    
    # 优先匹配常见 ESP32 的 VID/PID
    esp32_vid_pid = [
        (0x10C4, 0xEA60),  # CP210x
        (0x1A86, 0x7523),  # CH340
        (0x1A86, 0x55D4),  # CH340 (新版)
        (0x0403, 0x6001),  # FT232
        (0x303A, 0x1001),  # ESP32-S3 原生 USB
    ]
    
    for port in ports:
        # 按 VID/PID 匹配
        for vid, pid in esp32_vid_pid:
            if port.vid == vid and port.pid == pid:
                print(f"[启动器] 自动检测到 ESP32 串口: {port.device} ({port.description})")
                return port.device
        
        # 后备：按描述关键词匹配
        desc_lower = port.description.lower()
        if any(kw in desc_lower for kw in ['ch340', 'cp210', 'ft232', 'silicon labs', 'esp32', 'usb serial']):
            print(f"[启动器] 自动检测到串口: {port.device} ({port.description})")
            return port.device
    
    # 如果只有一个串口，直接使用（避免 Electron 等虚拟串口）
    if len(ports) == 1:
        print(f"[启动器] 仅发现一个串口: {ports[0].device}，自动使用")
        return ports[0].device
    
    return None


def start_yolo_server():
    """启动 YOLO 检测服务器"""
    global yolo_process
    
    # 如果已有运行中的进程，先停止
    stop_yolo_server()
    
    script_path = os.path.join(os.path.dirname(os.path.abspath(__file__)), YOLO_SCRIPT)
    
    if not os.path.exists(script_path):
        print(f"[启动器] 错误：找不到 {script_path}")
        return False
    
    print(f"[启动器] 正在启动 YOLO 服务器: {script_path}")
    
    try:
        # 在新窗口中启动，避免输出混合
        if sys.platform == "win32":
            yolo_process = subprocess.Popen(
                [sys.executable, script_path],
                cwd=os.path.dirname(script_path),
                creationflags=subprocess.CREATE_NEW_CONSOLE,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                text=True
            )
        else:
            yolo_process = subprocess.Popen(
                [sys.executable, script_path],
                cwd=os.path.dirname(script_path),
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                text=True
            )
        
        # 启动一个线程读取输出
        def read_output(proc, name):
            for line in proc.stdout:
                print(f"[YOLO-{name}] {line}", end='')
            for line in proc.stderr:
                print(f"[YOLO-{name} ERROR] {line}", end='')
        
        t = threading.Thread(target=read_output, args=(yolo_process, "OUT"), daemon=True)
        t.start()
        
        print(f"[启动器] YOLO 服务器已启动 (PID: {yolo_process.pid})")
        return True
        
    except Exception as e:
        print(f"[启动器] 启动失败: {e}")
        return False


def stop_yolo_server():
    """停止 YOLO 服务器"""
    global yolo_process
    if yolo_process and yolo_process.poll() is None:
        print(f"[启动器] 正在停止 YOLO 服务器 (PID: {yolo_process.pid})...")
        yolo_process.terminate()
        try:
            yolo_process.wait(timeout=5)
        except subprocess.TimeoutExpired:
            yolo_process.kill()
            yolo_process.wait()
        print("[启动器] YOLO 服务器已停止")
        yolo_process = None


def listen_serial(port, baud):
    """监听串口，解析 ESP32 指令"""
    global running
    
    while running:
        try:
            ser = serial.Serial(port, baud, timeout=1)
            print(f"\n[启动器] 已连接到 {port} @ {baud} baud")
            print(f"[启动器] 等待 ESP32 指令...\n")
            
            while running:
                try:
                    line = ser.readline().decode('utf-8', errors='ignore').strip()
                    if not line:
                        continue
                    
                    # 打印 ESP32 的串口输出（调试用）
                    if line.startswith("CMD:"):
                        print(f"[ESP32 CMD] {line[4:]}")
                        
                        if "START_YOLO_SERVER" in line:
                            print("\n" + "="*50)
                            print("[启动器] >>> 收到启动指令 <<<")
                            print("="*50)
                            start_yolo_server()
                        
                        elif line.startswith("ESP32_IP="):
                            esp32_ip = line[9:]
                            print(f"[启动器] ESP32 IP: {esp32_ip}")
                        
                        elif line.startswith("PC_HOST_IP="):
                            pc_ip = line[11:]
                            print(f"[启动器] 建议 PC IP: {pc_ip}")
                        
                    elif "=== System Ready ===" in line:
                        print("[启动器] ESP32 系统就绪")
                        
                except UnicodeDecodeError:
                    pass
                except serial.SerialException:
                    break
                except Exception as e:
                    print(f"[启动器] 读取错误: {e}")
                    break
            
            # 断开后等待重连
            if running:
                print(f"[启动器] 串口断开，5 秒后重试...")
                time.sleep(5)
                
        except serial.SerialException as e:
            print(f"[启动器] 无法打开串口 {port}: {e}")
            print(f"[启动器] 10 秒后重试...")
            time.sleep(10)
        except Exception as e:
            print(f"[启动器] 串口错误: {e}")
            time.sleep(5)


def signal_handler(sig, frame):
    """处理退出信号"""
    global running
    print("\n[启动器] 正在关闭...")
    running = False
    stop_yolo_server()
    sys.exit(0)


def main():
    global running
    
    parser = argparse.ArgumentParser(description="YOLO 启动器 - 监听 ESP32 串口自动启动 YOLO 服务器")
    parser.add_argument("--port", "-p", help="ESP32 串口号 (如 COM6)，不指定则自动查找")
    parser.add_argument("--baud", "-b", type=int, default=DEFAULT_BAUD, help=f"波特率 (默认 {DEFAULT_BAUD})")
    parser.add_argument("--list", "-l", action="store_true", help="列出所有可用串口")
    
    args = parser.parse_args()
    
    # 列出串口
    if args.list:
        print("可用串口:")
        ports = serial.tools.list_ports.comports()
        for port in sorted(ports):
            print(f"  {port.device}: {port.description} (VID={port.vid:04X}, PID={port.pid:04X})")
        return
    
    # 注册退出信号
    signal.signal(signal.SIGINT, signal_handler)
    signal.signal(signal.SIGTERM, signal_handler)
    
    # 确定串口
    port = args.port
    if not port:
        port = find_esp32_port()
        if not port:
            print("[启动器] 错误：找不到 ESP32 串口！")
            print("[启动器] 请手动指定: python yolo_launcher.py --port COMx")
            print("\n可用串口:")
            ports = serial.tools.list_ports.comports()
            for p in sorted(ports):
                print(f"  {p.device}: {p.description}")
            sys.exit(1)
    
    print(f"\n{'='*50}")
    print(f"YOLO 启动器")
    print(f"{'='*50}")
    print(f"串口: {port} @ {args.baud} baud")
    print(f"YOLO 脚本: {os.path.join(os.path.dirname(os.path.abspath(__file__)), YOLO_SCRIPT)}")
    print(f"{'='*50}")
    print("等待 ESP32 上电后自动启动 YOLO 检测服务...")
    print("按 Ctrl+C 退出\n")
    
    listen_serial(port, args.baud)


if __name__ == "__main__":
    main()
