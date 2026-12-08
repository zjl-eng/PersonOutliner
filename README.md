# 人物自动勾选系统 v1.0

基于 **YOLO + OpenCV DNN** 的人物自动检测与分割工具。支持两种输出模式：**轮廓勾选叠加**和**背景去除**。

## 功能特点

- 🔍 **自动人物检测**：使用 YOLOv8/v11-seg 深度学习模型自动识别照片中的人物
- ✏️ **轮廓勾选**：在原图上精确绘制人物轮廓线
- 🖼️ **背景去除**：自动移除背景，仅保留人物
- 📊 **素材库训练**：通过参考图片对自动校准最优检测参数
- 📝 **反馈机制**：独立的手动修正功能，不断完善检测效果
- 🖥️ **中文界面**：完整的 UTF-8 中文图形界面
- 📁 **智能导出**：自动将结果保存到"勾选人物导出"文件夹

## 系统要求

| 组件 | 版本要求 |
|------|----------|
| Windows / Linux / macOS | 64 位操作系统 |
| Visual Studio 2022 或 GCC 11+ | C++17 编译器 |
| CMake | 3.20+ |
| vcpkg | 最新版（依赖管理） |

## 依赖库

| 库 | 用途 |
|----|------|
| OpenCV (≥4.8) | 图像处理、DNN 推理 |
| GLFW (≥3.3) | 窗口管理 |
| Dear ImGui (≥1.90) | 图形界面 |
| OpenGL | 渲染后端 |
| nlohmann/json | JSON 序列化 |

## 快速开始

### 1. 安装 vcpkg

```powershell
# 克隆 vcpkg
git clone https://github.com/Microsoft/vcpkg.git C:\vcpkg
cd C:\vcpkg
.\bootstrap-vcpkg.bat

# 设置环境变量
setx VCPKG_ROOT "C:\vcpkg"
```

### 2. 安装依赖

```powershell
cd C:\vcpkg
.\vcpkg install opencv[core,imgproc,dnn,imgcodecs,jpeg,png]:x64-windows
.\vcpkg install glfw3:x64-windows
.\vcpkg install imgui[opengl3-binding,glfw-binding]:x64-windows
.\vcpkg install nlohmann-json:x64-windows

# 集成到 Visual Studio
.\vcpkg integrate install
```

### 3. 下载中文字体（可选）

下载 [Noto Sans SC Regular](https://fonts.google.com/noto/specimen/Noto+Sans+SC) 并放入 `resources/fonts/` 目录。

如果没有中文字体，程序会自动尝试使用系统的微软雅黑、宋体、黑体。

### 4. 下载 YOLO 模型

从 [Ultralytics](https://docs.ultralytics.com/) 下载预训练 ONNX 模型：

```bash
# 方法 1: 直接下载已导出的 ONNX
# 搜索 "yolov8n-seg.onnx" 或从官方仓库下载

# 方法 2: 使用 Python 自行导出（需要安装 ultralytics）
pip install ultralytics onnx
python -c "from ultralytics import YOLO; model = YOLO('yolov8n-seg.pt'); model.export(format='onnx')"
```

将 `.onnx` 文件放入 `models/` 目录。

### 5. 编译

```powershell
cd PersonOutliner
cmake --preset default -B build
cmake --build build --config Release
```

### 6. 运行

```powershell
.\build\Release\PersonOutliner.exe
```

或指定模型路径：

```powershell
.\build\Release\PersonOutliner.exe "C:\path\to\yolov8n-seg.onnx"
```

## 使用指南

### 使用模式（人物勾选）

1. 点击 **"导入图片"** 选择照片（支持 JPG/PNG/BMP）
2. 调整 **检测灵敏度** 滑块（数值越高越严格）
3. 点击 **"开始检测"** 自动勾选人物
4. 查看结果：
   - 按 `Ctrl` 键可临时查看原图对比
   - 通过菜单 **视图** 切换显示模式
5. 满意后点击 **"导出结果"** 保存到 `勾选人物导出/`

### 训练模式（素材库校准）

1. 准备好参考图片对：
   - 原始照片放入 `training_data/original/`
   - 对应的精确人物切图（白色人物/黑色背景）放入 `training_data/masks/`
   - 文件名需要匹配，如 `photo_001.jpg` ↔ `photo_001_mask.png`
2. 切换到 **训练模式**
3. 点击 **"导入参考图片对"** → **"开始校准"**
4. 程序自动搜索最优参数（约需 1-3 分钟）
5. 校准结果自动保存到 `training_data/calibration.json`

### 意见反馈

1. 完成检测后，点击 **"意见反馈"**
2. 使用 **画笔工具** 手动修正不满意的区域：
   - 🟢 添加人物区域
   - 🔴 移除人物区域
3. 添加备注说明
4. 点击 **"保存反馈"**，修正结果会加入素材库

## 项目结构

```
PersonOutliner/
├── CMakeLists.txt              # 构建配置
├── vcpkg.json                  # 依赖清单
├── README.md                   # 本文件
├── models/                     # ONNX 模型存放
├── training_data/              # 素材库（训练模式用）
│   ├── original/               #   原始照片
│   ├── masks/                  #   精确人物切图
│   └── calibration.json        #   校准参数
├── resources/fonts/            # 中文字体
├── feedback_data/              # 反馈记录
├── src/
│   ├── main.cpp                # 入口
│   ├── App.h/cpp               # 应用主控
│   ├── core/                   # 核心处理
│   │   ├── YoloDetector        # YOLO 推理引擎
│   │   ├── Segmentor           # mask 后处理
│   │   ├── Outliner            # 轮廓提取
│   │   ├── BackgroundRemover   # 背景去除
│   │   └── ImageUtils          # 图像工具
│   ├── gui/                    # ImGui 界面
│   │   ├── MainWindow          # 主窗口
│   │   └── FeedbackDialog      # 反馈对话框
│   ├── training/               # 训练/校准
│   │   ├── DataManager         # 素材库管理
│   │   └── Calibrator          # 参数校准
│   └── export/                 # 导出
│       └── ExportManager       # 结果导出
└── 勾选人物导出/               # 输出目录（自动创建）
```

## 常见问题

**Q: 检测不到人物？**
- 尝试降低灵敏度（滑块左移）
- 确认使用了支持分割的 YOLOv8-seg 模型
- 确保照片中人物清晰可见

**Q: 轮廓不够精确？**
- 在训练模式中导入更多参考图片对
- 运行校准优化参数
- 使用反馈功能手动修正边缘

**Q: 中文显示为方块？**
- 下载中文字体放入 `resources/fonts/`
- 或确保系统已安装微软雅黑/宋体

**Q: 如何移植到其他电脑？**
- 复制整个 `PersonOutliner` 目录
- 在目标电脑上安装 OpenCV 运行库
- 将所需的 DLL 一并复制（或静态链接编译）
- 确保 `models/` 中有 ONNX 模型文件

## 许可

本项目仅供学习和个人使用。
