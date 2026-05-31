"""
test_webcam.py - 使用 PC 本地摄像头测试植物病虫害分类模型
实时显示摄像头画面，显示分类结果，控制台打印识别结果
"""

import cv2
import torch
import torch.nn as nn
from torchvision import transforms
from PIL import Image
import time
import os

# ==================== 配置 ====================
MODEL_PATH = "D:\\ProDemo\\Final2\\src\\process\\yolo\\final\\best_model.pt"   # 模型路径
CLASSES_FILE = "D:\\ProDemo\\Final2\\src\\process\\yolo\\classes.txt"         # 类别名称文件（38行英文名）
IMG_SIZE = 128                       # 模型输入尺寸（与训练一致）
CONF_THRESHOLD = 0.5                 # 显示结果的置信度阈值
DEVICE = torch.device("cuda" if torch.cuda.is_available() else "cpu")
CAMERA_ID = 0                        # 摄像头ID（0为默认摄像头）

# ==================== 模型定义（与训练时一致） ====================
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
    transforms.Normalize(mean=[0.485, 0.456, 0.406], std=[0.229, 0.224, 0.225])
])

# ==================== 加载类别名称 ====================
def load_classes(class_file, num_classes):
    """从文本文件加载类别名，取前 num_classes 个"""
    classes = []
    if os.path.exists(class_file):
        with open(class_file, 'r', encoding='utf-8') as f:
            all_lines = [line.strip() for line in f.readlines() if line.strip()]
            classes = all_lines[:num_classes]
            if len(classes) < num_classes:
                print(f"警告：{class_file} 中只有 {len(classes)} 个名称，不足部分使用默认名称")
                for i in range(len(classes), num_classes):
                    classes.append(f"class_{i}")
    else:
        print(f"警告：未找到 {class_file}，使用默认类别名")
        classes = [f"class_{i}" for i in range(num_classes)]
    return classes

# ==================== 加载模型（自动检测类别数） ====================
def load_model(model_path, device):
    """加载模型，自动推断类别数"""
    if not os.path.exists(model_path):
        raise FileNotFoundError(f"模型文件不存在: {model_path}")
    
    checkpoint = torch.load(model_path, map_location=device)
    if 'model_state_dict' in checkpoint:
        state_dict = checkpoint['model_state_dict']
    else:
        state_dict = checkpoint
    
    # 推断类别数
    num_classes = None
    if 'classifier.7.weight' in state_dict:
        num_classes = state_dict['classifier.7.weight'].shape[0]
    else:
        for key in state_dict.keys():
            if 'classifier' in key and 'weight' in key and 'bias' not in key:
                num_classes = state_dict[key].shape[0]
                break
        if num_classes is None:
            raise RuntimeError("无法从模型文件中推断类别数")
    
    print(f"检测到模型类别数: {num_classes}")
    model = PlantDiseaseModel(num_classes=num_classes).to(device)
    model.load_state_dict(state_dict)
    model.eval()
    return model, num_classes

# ==================== 主程序 ====================
def main():
    print("正在加载模型...")
    try:
        model, num_classes = load_model(MODEL_PATH, DEVICE)
    except Exception as e:
        print(f"模型加载失败: {e}")
        return
    
    class_names = load_classes(CLASSES_FILE, num_classes)
    print(f"类别数量: {num_classes}")
    print(f"模型设备: {DEVICE}")
    print("初始化摄像头...")
    
    cap = cv2.VideoCapture(CAMERA_ID)
    if not cap.isOpened():
        print("无法打开摄像头，请检查设备连接")
        return
    
    # 获取摄像头实际分辨率
    width = int(cap.get(cv2.CAP_PROP_FRAME_WIDTH))
    height = int(cap.get(cv2.CAP_PROP_FRAME_HEIGHT))
    print(f"摄像头分辨率: {width}x{height}")
    print("按 'q' 键退出")
    
    fps_display = 0
    frame_count = 0
    start_time = time.time()
    last_result_text = "等待识别..."
    
    while True:
        ret, frame = cap.read()
        if not ret:
            print("无法获取摄像头画面")
            break
        
        frame_count += 1
        
        # 每 30 帧计算一次 FPS 用于显示
        if frame_count % 30 == 0:
            elapsed = time.time() - start_time
            fps_display = frame_count / elapsed
        
        # 对当前帧进行分类推理
        # 注意：为了流畅，可以每帧都推理，但如果性能不足可以跳帧。这里每帧都做。
        try:
            # 转换 BGR -> RGB -> PIL
            frame_rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
            pil_img = Image.fromarray(frame_rgb)
            input_tensor = transform(pil_img).unsqueeze(0).to(DEVICE)
            
            with torch.no_grad():
                outputs = model(input_tensor)
                probs = torch.softmax(outputs, dim=1)
                confidence, pred_idx = torch.max(probs, 1)
            
            pred_idx = pred_idx.item()
            confidence = confidence.item()
            
            if confidence >= CONF_THRESHOLD:
                class_name = class_names[pred_idx] if pred_idx < len(class_names) else f"class_{pred_idx}"
                result_text = f"{class_name} ({confidence:.2f})"
                # 也在控制台打印（每 1 秒左右打印一次即可，避免刷屏）
                if frame_count % 15 == 0:
                    print(f"[识别] {class_name} 置信度: {confidence:.3f}")
            else:
                result_text = f"未知 (置信度 {confidence:.2f})"
                if frame_count % 15 == 0:
                    print(f"[识别] 未知 置信度低: {confidence:.3f}")
            
            last_result_text = result_text
        except Exception as e:
            print(f"推理错误: {e}")
            last_result_text = "推理失败"
        
        # 在画面左上角显示识别结果和 FPS
        cv2.putText(frame, f"Result: {last_result_text}", (10, 30),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0, 255, 0), 2)
        cv2.putText(frame, f"FPS: {fps_display:.1f}", (10, 60),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 0), 1)
        
        # 显示画面
        cv2.imshow("Plant Disease Classification", frame)
        
        # 按键退出
        if cv2.waitKey(1) & 0xFF == ord('q'):
            break
    
    cap.release()
    cv2.destroyAllWindows()
    print("程序已退出")

if __name__ == "__main__":
    main()