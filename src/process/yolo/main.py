"""
植物病虫害分类服务器 - PC 端
自动检测模型类别数，支持动态类别加载
适配新训练的 38 类模型
"""

import os
import asyncio
import websockets
import cv2
import numpy as np
import json
import time
import torch
import torch.nn as nn
from torchvision import transforms
from PIL import Image

# ==================== 配置 ====================
HOST_IP = "0.0.0.0"                      # 监听所有网络接口（或指定 "192.168.1.6"）
WS_PORT = 8765                           # WebSocket 端口
MODEL_PATH = "final/best_model.pt"       # 模型路径（新训练的38类模型）
CLASSES_FILE = "classes.txt"             # 类别名称文件（必须包含38行，顺序与训练一致）
IMG_SIZE = 128                           # 模型输入尺寸（必须与训练时一致）
CONF_THRESHOLD = 0.5                     # 输出置信度阈值
DEVICE = torch.device("cuda" if torch.cuda.is_available() else "cpu")

# ==================== 模型定义（必须与训练时的结构完全一致） ====================
class PlantDiseaseModel(nn.Module):
    def __init__(self, num_classes=38):
        super().__init__()
        self.features = nn.Sequential(
            nn.Conv2d(3, 32, 3, padding=1),
            nn.BatchNorm2d(32),
            nn.ReLU(),
            nn.MaxPool2d(2),

            nn.Conv2d(32, 64, 3, padding=1),
            nn.BatchNorm2d(64),
            nn.ReLU(),
            nn.MaxPool2d(2),

            nn.Conv2d(64, 128, 3, padding=1),
            nn.BatchNorm2d(128),
            nn.ReLU(),
            nn.MaxPool2d(2),

            nn.Conv2d(128, 256, 3, padding=1),
            nn.BatchNorm2d(256),
            nn.ReLU(),
            nn.MaxPool2d(2),
        )

        # 计算全连接层输入维度: 256 * (128/16)^2 = 256 * 8 * 8 = 16384
        feature_size = IMG_SIZE // (2 ** 4)   # 128/16 = 8
        linear_input_size = 256 * feature_size * feature_size

        self.classifier = nn.Sequential(
            nn.Flatten(),
            nn.Linear(linear_input_size, 512),
            nn.ReLU(),
            nn.Dropout(0.3),
            nn.Linear(512, 256),
            nn.ReLU(),
            nn.Dropout(0.2),
            nn.Linear(256, num_classes)
        )

    def forward(self, x):
        x = self.features(x)
        x = self.classifier(x)
        return x

# ==================== 图像预处理 ====================
transform = transforms.Compose([
    transforms.Resize((IMG_SIZE, IMG_SIZE)),
    transforms.ToTensor(),
    transforms.Normalize(mean=[0.485, 0.456, 0.406],
                         std=[0.229, 0.224, 0.225])
])

# ==================== 加载类别名称 ====================
def load_classes(class_file, num_classes):
    """从文本文件加载类别名，取前 num_classes 个；若文件不存在或不足，则生成默认名称"""
    classes = []
    if os.path.exists(class_file):
        with open(class_file, 'r', encoding='utf-8') as f:
            all_lines = [line.strip() for line in f.readlines() if line.strip()]
            classes = all_lines[:num_classes]
            if len(classes) < num_classes:
                print(f"警告：{class_file} 中只有 {len(classes)} 个名称，少于模型的 {num_classes} 类，不足部分使用默认名称")
                for i in range(len(classes), num_classes):
                    classes.append(f"class_{i}")
    else:
        print(f"警告：未找到 {class_file}，使用默认类别名 class_0 ~ class_{num_classes-1}")
        classes = [f"class_{i}" for i in range(num_classes)]
    return classes

# ==================== 加载模型（自动检测类别数） ====================
def load_model(model_path, device):
    """加载模型，自动从 state_dict 中推断类别数"""
    if not os.path.exists(model_path):
        raise FileNotFoundError(f"模型文件不存在: {model_path}")

    checkpoint = torch.load(model_path, map_location=device)
    if 'model_state_dict' in checkpoint:
        state_dict = checkpoint['model_state_dict']
    else:
        state_dict = checkpoint

    # 从分类器最后一层权重形状推断类别数
    num_classes = None
    if 'classifier.7.weight' in state_dict:
        num_classes = state_dict['classifier.7.weight'].shape[0]
    else:
        # 备用：查找任何包含 'classifier' 和 'weight' 且不是 bias 的键
        for key in state_dict.keys():
            if 'classifier' in key and 'weight' in key and 'bias' not in key:
                num_classes = state_dict[key].shape[0]
                break
        if num_classes is None:
            raise RuntimeError("无法从模型文件中推断类别数，请检查模型结构")

    print(f"检测到模型类别数: {num_classes}")
    # 使用推断出的类别数实例化模型
    model = PlantDiseaseModel(num_classes=num_classes).to(device)
    model.load_state_dict(state_dict)
    model.eval()
    return model, num_classes

# ==================== 全局变量 ====================
model = None
class_names = None
total_frames = 0
total_clients = 0

async def handle_client(websocket):
    """处理单个 ESP32 客户端的连接"""
    global total_clients, total_frames
    total_clients += 1
    client_id = total_clients

    frame_count = 0
    start_time = time.time()
    print(f"\n{'='*50}")
    print(f"[客户端 #{client_id}] 已连接")
    print(f"远程地址: {websocket.remote_address}")
    print(f"{'='*50}")

    try:
        async for message in websocket:
            if isinstance(message, bytes):
                frame_count += 1
                total_frames += 1

                # 每 30 帧打印一次 FPS
                if frame_count % 30 == 0:
                    elapsed = time.time() - start_time
                    fps = frame_count / elapsed
                    print(f"[客户端 #{client_id}] 已处理 {frame_count} 帧 | {fps:.1f} FPS | 总帧数: {total_frames}")

                # 解码 JPEG 图像
                img_array = np.frombuffer(message, np.uint8)
                frame = cv2.imdecode(img_array, cv2.IMREAD_COLOR)
                if frame is None:
                    continue

                # BGR -> RGB -> PIL Image
                frame_rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
                pil_img = Image.fromarray(frame_rgb)

                # 预处理
                input_tensor = transform(pil_img).unsqueeze(0).to(DEVICE)

                # 推理
                with torch.no_grad():
                    outputs = model(input_tensor)
                    probs = torch.softmax(outputs, dim=1)
                    confidence, pred_idx = torch.max(probs, 1)

                pred_idx = pred_idx.item()
                confidence = confidence.item()

                # 构造返回 JSON
                if confidence >= CONF_THRESHOLD:
                    class_name = class_names[pred_idx] if pred_idx < len(class_names) else f"class_{pred_idx}"
                    response = {
                        "class_id": pred_idx,
                        "class_name": class_name,
                        "confidence": round(confidence, 4)
                    }
                else:
                    response = {
                        "class_id": -1,
                        "class_name": "unknown",
                        "confidence": round(confidence, 4)
                    }

                await websocket.send(json.dumps(response))

    except websockets.exceptions.ConnectionClosed:
        print(f"[客户端 #{client_id}] 连接已关闭")
    except Exception as e:
        print(f"[客户端 #{client_id}] 处理异常: {e}")
    finally:
        elapsed = time.time() - start_time
        print(f"[客户端 #{client_id}] 会话结束 | 处理 {frame_count} 帧 | 耗时 {elapsed:.1f} 秒")

async def main():
    """启动 WebSocket 服务器"""
    global model, class_names
    print(f"\n{'='*50}")
    print("植物病虫害分类服务器 (动态类别版)")
    print(f"{'='*50}")

    # 加载模型并获取实际类别数
    try:
        model, num_classes = load_model(MODEL_PATH, DEVICE)
    except Exception as e:
        print(f"模型加载失败: {e}")
        return

    # 加载类别名称（根据实际类别数）
    class_names = load_classes(CLASSES_FILE, num_classes)
    print(f"实际类别数: {num_classes}")
    if len(class_names) <= 10:
        print(f"类别名称: {class_names}")
    else:
        print(f"类别名称: {class_names[:5]} ... {class_names[-5:]}")

    print(f"模型设备: {DEVICE}")
    print(f"监听地址: {HOST_IP}:{WS_PORT}")
    print(f"输入尺寸: {IMG_SIZE}x{IMG_SIZE}")
    print(f"置信度阈值: {CONF_THRESHOLD}")
    print(f"{'='*50}")
    print("\n等待 ESP32 连接...\n")

    async with websockets.serve(handle_client, HOST_IP, WS_PORT):
        await asyncio.Future()  # 永久运行

if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("\n\n服务器已停止")