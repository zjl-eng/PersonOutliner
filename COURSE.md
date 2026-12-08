# 人物自动勾选项目 — 15 天功能实现教学

> 每天 2 小时。从一个具体的功能需求出发，学会它用什么实现、怎么调参、代码逻辑是什么。

---

## 课程编排逻辑

每一天围绕**一个具体功能**展开：

```
功能需求 → 用什么技术实现 → 核心知识点 → 关键代码 → 参数怎么调 → 动手验证
```

15 天结束后，你不仅能理解这个项目的每一行代码，还能独立修改和扩展它。

---

## 第 1 天：项目总览 + 项目管理 + Git 入门

**目标**：
1. 知道这个项目做什么、有哪些功能
2. 理解 CMake + vcpkg 怎么管理一个 C++ 项目
3. 会用 Git 做版本控制并上传到 GitHub
4. 成功编译运行，走通"导入→检测→导出"

**今天的时间分配**：

| 时间段 | 内容 | 时长 |
|--------|------|------|
| 1.1 | 这个项目解决什么问题 | 10 分钟 |
| 1.2 | 打开程序，认识每个功能区域 | 10 分钟 |
| 1.3 | 项目文件结构：每个文件是干什么的 | 10 分钟 |
| 1.4 | **项目管理核心**：CMake + vcpkg 是怎么工作的 | 30 分钟 |
| 1.5 | **Git 从零开始**：初始化、提交、推送到远程 | 35 分钟 |
| 1.6 | 编译运行 + 走通全流程 | 25 分钟 |

---

### 1.1 这个项目解决什么问题（10 分钟）

**一句话**：给程序一张照片，它自动把里面的人用绿色线条勾出来，还能把背景去掉只留人。

```
输入：photo.jpg                   输出：photo_outlined.jpg    photo_cutout.jpg
┌──────────────┐                ┌──────────────┐        ┌──────────────┐
│   🧍          │                │ ╭🧍╮         │        │   🧍          │
│  /|\    🌳    │  ──→           │ │/|\│   🌳    │  ──→   │  /|\         │
│  / \    🏠    │                │ ╰/ \╯   🏠    │        │  / \         │
└──────────────┘                └──────────────┘        └──────────────┘
  原始照片                        绿色轮廓标记人物            白色背景只留人物
```

**技术栈**：C++17 + OpenCV（图像处理）+ YOLO（AI 检测）+ Dear ImGui（图形界面）+ CMake（构建系统）。

---

### 1.2 打开程序，认识每个功能区域（10 分钟）

程序运行后的界面布局：

```
┌─────────────────────────────────────────────────────────┐
│  菜单栏：文件(F)  视图(V)  帮助(H)                       │
├───────────┬─────────────────────────────────────────────┤
│  控制面板   │                                             │
│  (左侧)    │          图像显示区域 (右侧)                  │
│            │                                             │
│ 模式切换    │      显示原图 / 轮廓图 / 去背图              │
│ 灵敏度滑块  │      按 Ctrl 键可临时对比原图               │
│ 轮廓线宽    │                                             │
│ 输出选项    │                                             │
│ [导入图片]  │                                             │
│ [开始检测]  │                                             │
│ [导出结果]  │                                             │
│ [意见反馈]  │                                             │
├───────────┴─────────────────────────────────────────────┤
│  日志输出区域（底部）：显示操作记录、检测结果、错误提示      │
├─────────────────────────────────────────────────────────┤
│  状态栏（最底部）：当前模式 | 图片状态 | 就绪              │
└─────────────────────────────────────────────────────────┘
```

| 界面区域 | 功能 | 对应代码文件 |
|----------|------|-------------|
| **控制面板**（左侧） | 模式切换、灵敏度滑块、导入/检测/导出按钮 | `MainWindow.cpp` → `renderControlPanel()` |
| **图像显示区**（右侧大区） | 查看原图、轮廓图、去背图 | `MainWindow.cpp` → `renderImagePanel()` |
| **菜单栏**（顶部） | 文件、视图、帮助 | `MainWindow.cpp` → `renderMenuBar()` |
| **日志区**（底部） | 显示操作记录和结果 | `MainWindow.cpp` → `renderLogPanel()` |
| **状态栏**（最底） | 当前模式和状态 | `MainWindow.cpp` → `renderStatusBar()` |
| **反馈窗口**（弹出） | 手动修正不满意的结果 | `FeedbackDialog.cpp` |

两种工作模式：

| 模式 | 做什么 | 什么时候用 |
|------|--------|-----------|
| **使用模式** | 导入照片 → 检测人物 → 导出结果 | 日常使用 |
| **训练模式** | 导入参考图对 → 自动搜索最优参数 | 前期校准，提高准确度 |

---

### 1.3 项目文件结构：每个文件是干什么的（10 分钟）

```
PersonOutliner/                         ← 项目根目录
├── CMakeLists.txt                      ← 构建规则：告诉编译器怎么编译
├── vcpkg.json                          ← 依赖清单：声明需要哪些第三方库
├── CMakePresets.json                   ← 预设配置：告诉 CMake 用 vcpkg
├── README.md                           ← 项目说明文档
├── COURSE.md                           ← 本教学文件
│
├── models/                             ← 存放 AI 模型文件 (.onnx)
│   └── yolov8n-seg.onnx                ←   YOLO 分割模型 (~13MB)
│
├── training_data/                      ← 素材库（训练模式用）
│   ├── original/                       ←   原始照片
│   ├── masks/                          ←   精确人物切图
│   └── calibration.json                ←   校准参数（自动生成）
│
├── resources/fonts/                    ← 中文字体文件
├── feedback_data/                      ← 用户反馈记录
├── 勾选人物导出/                       ← 输出目录（自动创建）
│
└── src/                                ← 全部源代码
    ├── main.cpp                        ← 程序入口              //入口和其他代码的连接是啥，做了什么？
    ├── App.h / App.cpp                 ← "大脑"：协调所有模块   //解释所谓协调所有板块是啥意思？
    │
    ├── core/                           ← 算法核心：图像处理逻辑     //前面存储了算法模型，那这里这个core干了什么，所谓推理是啥？
    │   ├── YoloDetector.h/.cpp         ←   AI 模型推理
    │   ├── Segmentor.h/.cpp            ←   mask 后处理
    │   ├── Outliner.h/.cpp             ←   轮廓提取+绘制
    │   ├── BackgroundRemover.h/.cpp    ←   背景去除
    │   └── ImageUtils.h/.cpp           ←   图片读写工具
    │
    ├── gui/                            ← 界面：窗口、按钮、显示       
    │   ├── MainWindow.h/.cpp           ←   主窗口
    │   └── FeedbackDialog.h/.cpp       ←   反馈对话框
    │
    ├── training/                       ← 训练校准
    │   ├── DataManager.h/.cpp          ←   素材库管理
    │   └── Calibrator.h/.cpp           ←   参数搜索
    │
    └── export/
        └── ExportManager.h/.cpp        ← 结果导出
```

**关键认知**：
- `.h` 文件 = 头文件，声明"有什么函数、什么类"
- `.cpp` 文件 = 实现文件，写函数的具体逻辑
- 一个模块 = 一组 `.h` + `.cpp`，如 `YoloDetector.h` + `YoloDetector.cpp`

---

### 1.4 项目管理核心：CMake + vcpkg 是怎么工作的（30 分钟）

> **为什么需要学这个**：你不可能永远写单文件程序。一旦项目超过 3 个文件、用到第三方库，就需要构建系统。CMake 是 C++ 生态的事实标准。

#### 1.4.1 没有构建系统时怎么编译（5 分钟）

```powershell
# 单文件程序：直接一行命令
g++ main.cpp -o main.exe

# 多文件程序：需要列出所有文件
g++ main.cpp App.cpp YoloDetector.cpp Segmentor.cpp ... -o main.exe

# 用到第三方库：需要指定 include 路径和 lib 路径
g++ main.cpp ... -o main.exe ^
    -I"C:/opencv/include" ^          # 去哪找头文件
    -L"C:/opencv/lib" ^              # 去哪找库文件
    -lopencv_core -lopencv_imgproc   # 链接哪些库
```

当项目有 30 个 `.cpp` 文件、5 个外部库时，手工敲命令就不可行了。

#### 1.4.2 CMake 解决什么问题（10 分钟）

CMake 是一个"构建规则描述语言"——你用 CMake 语法写一个 `CMakeLists.txt`，描述你的项目结构，然后 CMake 自动生成编译命令。

```
CMakeLists.txt      cmake            Makefile/项目文件     make/msbuild       .exe
(你写的规则)    ────→  (配置)  ────→  (中间产物)      ────→  (编译)  ────→  可执行文件
```

**打开项目的 `CMakeLists.txt`**，看最关键的几行：

```cmake
# 1. 项目基本信息
cmake_minimum_required(VERSION 3.20)         # 要求 CMake 版本 ≥ 3.20
project(PersonOutliner VERSION 1.0.0)         # 项目名称和版本
set(CMAKE_CXX_STANDARD 17)                    # 使用 C++17 标准

# 2. 找第三方库
find_package(OpenCV REQUIRED)                 # "去找 OpenCV，找不到就报错"
find_package(glfw3 REQUIRED)                  # "去找 GLFW"
find_package(imgui REQUIRED)                  # "去找 ImGui"
find_package(nlohmann_json REQUIRED)          # "去找 JSON 库"

# 3. 收集所有 .cpp 源文件
file(GLOB_RECURSE SOURCES src/*.cpp src/*.h)  # "把 src/ 下所有 .cpp/.h 收集起来"

# 4. 生成可执行文件
add_executable(${PROJECT_NAME} ${SOURCES})    # "用这些源文件生成 PersonOutliner.exe"

# 5. 链接库
target_link_libraries(${PROJECT_NAME} PRIVATE
    ${OpenCV_LIBS}        # "链接 OpenCV 的库文件"
    glfw                   # "链接 GLFW"
    imgui::imgui           # "链接 ImGui"
)
```

**CMake 的核心命令对照表**：

| 命令 | 做什么 | 类比 |
|------|--------|------|
| `find_package(X)` | 找到安装好的库 X | 去仓库取原材料 |
| `add_executable(A B)` | 用源文件 B 生成可执行文件 A | 宣布要做什么产品 |
| `target_link_libraries(A B)` | 把库 B 链接到目标 A | 把原材料组装进产品 |
| `target_include_directories(A B)` | 告诉编译器去哪找头文件 | 给工人指明材料位置 |

#### 1.4.3 vcpkg 解决什么问题（10 分钟）

CMake 只负责"找到库"，但不负责"安装库"。vcpkg 就是负责安装的。

```
没有 vcpkg 时：                      有 vcpkg 时：
1. 去 OpenCV 官网下载安装包           1. 在 vcpkg.json 里写 "opencv"
2. 手动配置环境变量                    2. 运行 vcpkg install
3. 去 GLFW 官网下载源码                3. 所有库自动下载、编译、安装
4. 手动编译 GLFW                      4. CMake 通过 find_package 自动找到
5. 去 ImGui 的 GitHub 下载源码
6. ...（每个库重复一遍）
```

**vcpkg.json 就是"依赖清单"**：

```json
{
    "dependencies": [
        "opencv",        // "我需要 OpenCV"
        "glfw3",         // "我需要 GLFW"
        "imgui",         // "我需要 ImGui"
        "nlohmann-json"  // "我需要 JSON 库"
    ]
}
```

**CMakePresets.json 告诉 CMake 用 vcpkg**：

```json
{
    "toolchainFile": "$env{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
    // ↑ "用 vcpkg 的工具链文件来配置 CMake"
}
```

#### 1.4.4 三者协作流程图（5 分钟）

```
vcpkg.json                 CMakeLists.txt              CMakePresets.json
  "我需要                     "把这些文件                  "用 vcpkg 的
   opencv,                   编译成 .exe,                工具链来
   glfw,                     链接这些库"                 查找库"
   imgui"
     │                            │                          │
     └────────────────────────────┼──────────────────────────┘
                                  │
                                  ▼
                          cmake --preset default -B build
                                  │
                     ┌────────────┼────────────┐
                     ▼            ▼            ▼
              下载 OpenCV    下载 GLFW    下载 ImGui
              (vcpkg 自动完成)
                     │            │            │
                     └────────────┼────────────┘
                                  ▼
                          生成 build 目录
                          (Makefile / .sln)
                                  │
                                  ▼
                      cmake --build build
                                  │
                                  ▼
                        PersonOutliner.exe
```

---

### 1.5 Git 从零开始：初始化、提交、推送到远程（35 分钟）

> **为什么需要学这个**：代码会不断修改，Git 让你能随时回到之前的版本、和别人协作、备份到云端。这是软件工程最基础的技能。

#### 1.5.1 Git 是什么（5 分钟）

Git 是一个**版本控制系统**。它像一个"存档系统"——每次你觉得代码到了一个可以保存的状态，就创建一个"存档点"（commit）。以后随时可以回到任意存档点。

```
时间线：
  v1.0 ───── v1.1 ───── v1.2 ───── v2.0 ───── ...
  commit1   commit2   commit3   commit4
  初始项目   加了GUI   修了bug   加了训练功能

你可以随时：git checkout commit2 → 回到"加了GUI"时的代码状态
```

**三个核心区域**：

```
工作目录                  暂存区                    本地仓库              远程仓库
(你正在改的文件)    →    (准备提交的文件)    →    (已提交的历史)    →    (GitHub)
     │                      │                       │                    │
  git add               git commit              git push
```

#### 1.5.2 实战：第一次用 Git 管理这个项目（20 分钟）

打开终端，进入项目目录，按顺序执行：

```bash
# ===== 第 1 步：初始化 Git 仓库 =====
cd D:\CPP_Projects\Cherno_Course\PersonOutliner
git init
# 输出: Initialized empty Git repository in .../.git/
# 含义: 在项目目录下创建了一个 .git 隐藏文件夹，Git 用它存储所有版本信息


# ===== 第 2 步：告诉 Git 哪些文件不要追踪 =====
# 创建 .gitignore 文件（有些文件不应该提交到仓库）
```

**创建 `.gitignore` 文件**（项目根目录下新建）：

```bash
# 用任意文本编辑器创建，内容如下：
```

```gitignore
# 编译产物（每个人可以自己编译）
build/
*.exe
*.obj
*.o

# vcpkg 安装的库（通过 vcpkg.json 声明即可）
vcpkg_installed/

# AI 模型文件（太大，13MB+，单独下载）
models/*.onnx
models/*.pt

# 用户数据
勾选人物导出/*
feedback_data/*
!feedback_data/.gitkeep

# IDE 临时文件
.vs/
.vscode/
*.user
```

```bash
# ===== 第 3 步：第一次提交 =====

# 3a. 把当前目录下所有文件加入暂存区
git add .
# 含义: "这些文件我准备提交了"

# 3b. 查看暂存区里有什么
git status
# 输出: 会列出所有将要被提交的文件（绿色）和被忽略的文件（不显示）

# 3c. 创建第一个提交（存档点）
git commit -m "初始版本：人物自动勾选系统 v1.0"
# -m 后面是提交信息，用简洁的话描述这次改了什么

# 输出示例:
# [master (root-commit) a1b2c3d] 初始版本：人物自动勾选系统 v1.0
#  34 files changed, 4500 insertions(+)
#  ↑ 哈希值（唯一标识）    ↑ 统计信息


# ===== 第 4 步：关联远程仓库（GitHub） =====
# 先在 GitHub 网站上创建一个空仓库（不要勾选 README/.gitignore/LICENSE）
# 然后在终端执行：

git remote add origin https://github.com/你的用户名/PersonOutliner.git
# 含义: 给远程仓库起个名字叫 "origin"，指向这个 URL

# 推送本地代码到 GitHub
git branch -M main              # 把主分支改名为 main
git push -u origin main         # 推送到 GitHub，-u 表示记住这个对应关系
# 第一次推送会要求输入 GitHub 用户名和密码（或 token）
```

#### 1.5.3 日常开发中的 Git 工作流（10 分钟）

```bash
# 每次改完代码后：
git status                    # 看改了哪些文件
git add .                     # 把所有改动加入暂存区
git commit -m "修复了检测不到人物的 bug"  # 创建提交

# 每天结束时：
git push                      # 推送到 GitHub（备份 + 同步）

# 查看历史：
git log --oneline             # 看提交历史（精简格式）
# 输出:
# a1b2c3d 修复了检测不到人物的 bug
# e4f5g6h 添加了轮廓线宽调节功能
# i7j8k9l 初始版本：人物自动勾选系统 v1.0

# 回到之前的版本看看：
git checkout i7j8k9l          # 回到初始版本（只读）
git checkout main             # 回到最新版本

# 如果改坏了想撤销：
git diff                      # 看具体改了什么
git checkout -- 文件名         # 撤销单个文件的修改
git reset --hard HEAD         # 撤销所有未提交的修改（危险操作！）
```

**写提交信息的好习惯**：

```
好的提交信息：                     不好的提交信息：
"修复 YoloDetector 在高分辨率       "改了一下"
 图片上检测失败的问题"               "update"
"添加轮廓线宽 GUI 滑块"             "fix"
"重构 Segmentor 后处理管道"          "123"
```

---

### 1.6 编译运行 + 走通全流程（25 分钟）

#### 1.6.1 环境安装（一次性，如果还没做）

```powershell
# 1. 安装 vcpkg
git clone https://github.com/Microsoft/vcpkg.git C:\vcpkg
cd C:\vcpkg
.\bootstrap-vcpkg.bat
setx VCPKG_ROOT "C:\vcpkg"
# ↑ 设置环境变量后需要关闭并重新打开终端

# 2. 安装本项目需要的库（只需一次，约 20 分钟）
cd C:\vcpkg
.\vcpkg install opencv[core,imgproc,dnn,imgcodecs,jpeg,png]:x64-windows
.\vcpkg install glfw3:x64-windows
.\vcpkg install imgui[opengl3-binding,glfw-binding]:x64-windows
.\vcpkg install nlohmann-json:x64-windows
```

#### 1.6.2 编译和运行

```powershell
cd D:\CPP_Projects\Cherno_Course\PersonOutliner

# 配置（第一次或修改 CMakeLists.txt 后执行）
cmake --preset default -B build

# 编译（每次改代码后执行）
cmake --build build --config Release

# 运行
.\build\Release\PersonOutliner.exe
```

#### 1.6.3 模型文件

将 `yolov8n-seg.onnx` 放到 `models/` 目录。获取方式：

```powershell
# 方法 1: 用 Python 导出（推荐）
pip install ultralytics onnx
python -c "from ultralytics import YOLO; m = YOLO('yolov8n-seg.pt'); m.export(format='onnx', imgsz=640)"

# 方法 2: 从 GitHub Releases 下载预导出文件
# 搜索 "yolov8n-seg.onnx download"
```

#### 1.6.4 走通全流程

1. 启动程序 → 观察界面布局
2. 点击 **"导入图片"** → 选一张包含人物的 JPG 照片
3. 观察日志区显示 "图片加载成功" + 尺寸信息
4. 调整 **检测灵敏度** 滑块到 0.5
5. 点击 **"开始检测"** → 观察进度条 → 看到结果
6. 按住 **Ctrl 键** → 临时对比原图和结果（松开恢复）
7. 通过 **视图 → 背景去除图** 切换显示模式
8. 点击 **"导出结果"** → 去 `勾选人物导出/` 检查文件

**如果检测不到人**：降低灵敏度到 0.3。如果仍不行 → 确认 `models/` 有 `.onnx` 文件 → 确认模型是分割版（文件名含 `-seg`）。

---

详细信息显示### 第 1 天课后：记录第一次 Git 提交

```bash
cd D:\CPP_Projects\Cherno_Course\PersonOutliner
git status                    # 确认没有未提交的改动
git log --oneline             # 看到你的第一次提交
```

从此之后，**每完成一天的课程内容、代码有实质改动时，做一次 `git add .` + `git commit`**。这是养成工程习惯的第一步。

> **项目管理学习时间线建议**：
> - 第 1 天：Git 基础（init/add/commit/push）+ CMake 基础概念
> - 第 5 天：Git 分支（branch/merge），尝试在新分支上实验
> - 第 10 天：CMake 进阶（自定义选项、条件编译），回顾 vcpkg 的 triplet 概念
> - 第 14 天：Git 标签（tag）做版本发布，.gitignore 优化
> - 第 15 天：移植到另一台电脑（完整验证 CMake + vcpkg 的可移植性）

---

## 第 2 天：图片怎么加载和显示 — ImageUtils 模块

**功能需求**：程序的第一步是把用户选的照片读进内存，处理完后还要存回磁盘。

### 2.1 图片在 C++ 里是什么（20 分钟）

OpenCV 用 `cv::Mat` 表示一张图片。可以把它理解为一个"像素表格"：

```
一张 1920×1080 的彩色照片：
┌─────────────────────────────┐
│ (0,0)  B=120 G=80  R=200   │  ← 第 0 行第 0 列的像素
│ (0,1)  B=115 G=85  R=195   │  ← 第 0 行第 1 列
│  ...        ...             │
│ (1079,1919) B=... G=... R=...│ ← 最后一行最后一列
└─────────────────────────────┘

cv::Mat image(1080, 1920, CV_8UC3);
//              ↑      ↑      ↑
//            行数    列数   类型：8位无符号整数，3通道(B,G,R)
```

几个关键概念：

| 概念 | 代码表示 | 含义 |
|------|---------|------|
| 彩色图 | `CV_8UC3` | 每个像素存 3 个字节：Blue, Green, Red |
| 灰度图 | `CV_8UC1` | 每个像素 1 个字节：0=黑, 255=白 |
| 二值 mask | `CV_8UC1`, 值只有 0 或 255 | 0=不是人物, 255=是人物 |
| 读取像素 | `image.at<cv::Vec3b>(y, x)` | 获取第 y 行第 x 列的 BGR 值 |     //三通道的值怎么填、怎么看数值？

**注意**：OpenCV 用 **BGR** 而不是 RGB（历史原因），这是最常见的坑。

### 2.2 核心函数：读图和写图（30 分钟）

打开 `src/core/ImageUtils.cpp`，看最基础的两个函数：

```cpp
// === 读图 ===
cv::Mat loadImage(const std::string& path, std::string& errorMsg) {
    // 1. 先检查文件存不存在
    if (!std::filesystem::exists(path)) {   //::exists是啥
        errorMsg = "文件不存在: " + path;
        return cv::Mat();  // 返回空 Mat
    }

    // 2. 用 OpenCV 读取（核心就这一句）
    cv::Mat image = cv::imread(path, cv::IMREAD_COLOR);
    //                                 ↑ 以彩色模式读取

    // 3. 读失败了返回空
    if (image.empty()) {   //image.empty()为何能操作为判断类型，同时，image和empty分别是什么？
        errorMsg = "无法加载图片，请确认文件格式正确";  //文件格式支持什么类型，程序如何判断
        return cv::Mat();
    }

    return image;
}
```

```cpp
// === 写图 ===
bool saveImage(const std::string& path, const cv::Mat& image,
               int jpgQuality = 95) {
    // 1. 确保目标文件夹存在
    auto parentDir = std::filesystem::path(path).parent_path();
    std::filesystem::create_directories(parentDir);   ///create_directories(parentDir)干嘛的

    // 2. 根据扩展名选择编码参数
    std::vector<int> params;
    if (扩展名是 .jpg) {
        params = { cv::IMWRITE_JPEG_QUALITY, jpgQuality };  // 质量 0-100
    }//质量如何判断的，函数自主匹配？

    // 3. 写入磁盘（核心就这一句）
    return cv::imwrite(path, image, params);
}//这怎么就写入磁盘了，然后写入哪个地方了？bool ok = cv::imwrite(path, image, params);
//     if (!ok) {
//         errorMsg = "图片保存失败: " + path;
//     }
//     return ok;   
// 你得解释此时imweite做了什么，然后返回ok是干什么

**知识点**：`cv::imread` 和 `cv::imwrite` 是 OpenCV 的图片 I/O 函数。支持 JPG、PNG、BMP、TIFF、WebP 等格式，自动根据扩展名决定编码方式。

**可调参数**：
| 参数 | 默认值 | 含义 | 调大效果 | 调小效果 |
|------|--------|------|----------|----------|
| `jpgQuality` | 95 | JPEG 压缩质量 | 文件更大，画质更好 | 文件更小，有压缩痕迹 |

### 2.3 图片格式转换和缩放（20 分钟）

```cpp
// 本项目中常用的几个转换函数，都在 ImageUtils.cpp 中

// 1. 保持比例缩放（用于在 GUI 窗口中显示）
cv::Mat resizeToFit(const cv::Mat& image, int maxWidth, int maxHeight) {
    double scaleW = (double)maxWidth / image.cols;   
    double scaleH = (double)maxHeight / image.rows;
    double scale = std::min(scaleW, scaleH);  // 取更小的，保证不超出
    cv::Mat resized;
    cv::resize(image, resized, cv::Size(), scale, scale, cv::INTER_AREA);
    return resized;
}//解释col和row是什么，scale是做什么的，然后resize是新尺寸吗，既然如此，这些参数是什么。
// 调用: cv::Mat small = ImageUtils::resizeToFit(bigImage, 800, 600);

// 2. 获取文件基本信息
std::string basename = ImageUtils::getBasename("C:/photos/vacation.jpg");
// → "vacation"
//此时，vacation是如何来的，我没有提供这个地址吧
std::string ext = ImageUtils::getExtension("C:/photos/vacation.jpg");
// → ".jpg"

// 3. 检查是否为支持的格式
bool ok = ImageUtils::isSupportedFormat("photo.png");  // → true
bool bad = ImageUtils::isSupportedFormat("photo.gif"); // → false

// 4. 生成时间戳
std::string ts = ImageUtils::getTimestamp();  // → "20260724_143022"
```
//此时缩放大小如何控制，还是说只能是固定的大小
### 2.4 代码的实际调用链（20 分钟）

当用户在 GUI 点击"导入图片"时，发生了什么：

```
1. MainWindow 检测到按钮被点击
   ↓
2. 触发回调 → App::onImportImage()
   ↓  位置: src/App.cpp
3. 打开系统文件选择对话框
   auto files = openFileDialog("图片文件 (*.jpg;*.jpeg;*.png;*.bmp)");
   ↓
4. 取第一个选中的文件，调用 ImageUtils 加载
   std::string errorMsg;
   cv::Mat image = ImageUtils::loadImage(files[0], errorMsg);
   ↓  位置: src/core/ImageUtils.cpp:18
5. 如果加载成功，传给 GUI 显示
   m_window->setOriginalImage(image);   // 存到 MainWindow 的成员变量
   m_window->addLogSuccess("图片加载成功: vacation (1920x1080)");
   ↓  位置: src/gui/MainWindow.cpp (setOriginalImage 和 addLogSuccess)
6. MainWindow 内部把 cv::Mat 转成 OpenGL 纹理
   m_texOriginal = createGLTexture(image);  // RGB 格式的 GPU 纹理
   ↓
7. 下一帧渲染时显示在图像区域
```
//这个逻辑链条能不能详细一点
### 2.5 动手验证（30 分钟）

写一个独立的小程序测试读图和写图（不依赖整个项目）：

```cpp
// test_image.cpp
#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <iostream>

int main() {
    // 1. 读图
    cv::Mat img = cv::imread("test.jpg", cv::IMREAD_COLOR);
    if (img.empty()) {
        std::cout << "读图失败！" << std::endl;
        return 1;
    }
    std::cout << "图片尺寸: " << img.cols << " x " << img.rows << std::endl;
    std::cout << "通道数: " << img.channels() << std::endl;

    // 2. 转灰度
    cv::Mat gray;
    cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);
    cv::imwrite("test_gray.jpg", gray);

    // 3. 缩放成一半
    cv::Mat half;
    cv::resize(img, half, cv::Size(), 0.5, 0.5);
    cv::imwrite("test_half.jpg", half);

    // 4. 取左上角 200×200 的区域
    cv::Mat crop = img(cv::Rect(0, 0, 200, 200));
    cv::imwrite("test_crop.jpg", crop);

    std::cout << "处理完成！" << std::endl;
    return 0;
}
```

编译（脱离主项目的独立编译）：
```powershell
g++ -std=c++17 test_image.cpp -o test_image.exe ^
    -I"C:/vcpkg/installed/x64-windows/include" ^
    -L"C:/vcpkg/installed/x64-windows/lib" ^
    -lopencv_core4 -lopencv_imgcodecs4 -lopencv_imgproc4
```

**验证清单**：
- [ ] 能成功加载一张 JPG/PNG/BMP
- [ ] 能正确打印图片尺寸
- [ ] 能保存灰度图和缩放图
- [ ] 加载不存在的文件时，`image.empty()` 为 true

---

## 第 3 天：AI 怎么"看"图片 — YOLO 概念和模型推理

**功能需求**：给程序一张照片，它能找出里面所有人在什么位置。

### 3.1 从一个具体问题出发（10 分钟）

```
问题：这张 4032×3024 的照片里，人在哪？
┌────────────────────┐
│       🧍            │
│      /|\    🌳      │
│      / \            │
│               🏠    │
└────────────────────┘

期望输出：
人物1：位置 (1200, 800, 600, 1800) ← 矩形框
       ↑x    ↑y   ↑宽   ↑高
置信度：0.92  ← 模型有多确定这个框里是人
```

### 3.2 用什么技术解决：YOLO 模型（20 分钟）

YOLO = **Y**ou **O**nly **L**ook **O**nce

这个技术思路很简单：把整张图一次性输入神经网络，网络直接输出"图上哪些位置有什么物体"。

```
输入图片 (640×640) → [YOLO 神经网络] → 输出：
                                        位置1: 人, 置信度0.92
                                        位置2: 人, 置信度0.87
                                        位置3: 狗, 置信度0.65
                                        ...共检测到约几十个候选
```

**为什么叫 YOLO**：传统方法要"滑窗"扫描图片多次，YOLO 看一次就出结果，所以快。

### 3.3 YOLO 模型在项目中的位置（15 分钟）

项目使用的是 **YOLOv8-seg** 版本（seg = segmentation，能做分割），导出为 **ONNX 格式**。

```
训练阶段（线下，用 Python 完成）：          推理阶段（我们的 C++ 程序）：
COCO 数据集（几十万张标注图片）             我们的照片 (.jpg)
       ↓                                           ↓
PyTorch 训练（GPU 跑几小时）               OpenCV DNN 模块加载 ONNX
       ↓                                           ↓
导出 ONNX 模型文件（约 13MB）               cv::dnn::Net::forward()
       ↓                                           ↓
放入 models/yolov8n-seg.onnx              得到检测结果（坐标+置信度+mask）
```

**关键点**：我们不需要训练模型。PyTorch 训练是模型开发者做的事。我们只做**推理**（inference）：加载别人训练好的模型，喂图片，取结果。

### 3.4 模型推理的核心代码（40 分钟）

打开 `src/core/YoloDetector.cpp`，找到 `detect()` 函数。整个推理分三步：

**第 1 步：预处理**（`preprocess()` 函数）

```cpp
// 模型要求输入是 640×640 的 RGB 图片，像素值归一化到 [0,1]
// 但用户的照片可能是任意尺寸，所以先做转换：

cv::Mat preprocess(const cv::Mat& image) {
    // a. 保持宽高比缩放到 640 以内
    float scale = std::min(640.0f / image.cols, 640.0f / image.rows);
    cv::Mat resized;
    cv::resize(image, resized, cv::Size(image.cols * scale, image.rows * scale));

    // b. 用灰色填充到精确 640×640（这叫 letterbox）
    int padW = 640 - resized.cols;
    int padH = 640 - resized.rows;
    cv::copyMakeBorder(resized, padded,
        padH/2, padH-padH/2,   // 上下各填一半
        padW/2, padW-padW/2,   // 左右各填一半
        cv::BORDER_CONSTANT, cv::Scalar(114, 114, 114));  // 灰色

    // c. 转成神经网络需要的格式：BGR→RGB + 归一化
    cv::Mat blob = cv::dnn::blobFromImage(padded,
        1.0 / 255.0,           // 归一化：255→1.0
        cv::Size(640, 640),    // 目标尺寸
        cv::Scalar(0, 0, 0),   // 不再减均值
        true);                  // swapRB: BGR→RGB
    return blob;
}
```

可视化这个过程：
```
原图 1920×1080                letterbox 640×640
┌──────────────┐             ┌──────────────┐
│              │             │██████████████│ ← 灰色填充
│   🧍         │    →       │   🧍         │
│  /|\    🌳   │             │  /|\    🌳   │
│              │             │██████████████│
└──────────────┘             └──────────────┘
```

**第 2 步：推理**（在 `detect()` 中）

```cpp
// 把预处理好的数据喂给网络，执行前向传播
m_net.setInput(blob);                         // 设置输入
std::vector<cv::Mat> outputs;
m_net.forward(outputs, outNames);             // 执行推理！

// outputs[0]: 检测结果  [1, 116, 8400]
//    116 = 4(框坐标) + 80(类别) + 32(mask系数)
//    8400 = 模型在图片上划分的检测位置数量
//
// outputs[1]: mask原型  [1, 32, 160, 160]
//    用于生成精确的分割轮廓
```

**第 3 步：后处理**（`postprocess()` 函数）

模型输出的 8400 个预测里，大多数是"没有东西"或"置信度很低"。需要筛选：

```cpp
for (int p = 0; p < 8400; ++p) {
    // 找出这个预测格子里置信度最高的类别
    float maxScore = 0.0f;
    int bestClass = 0;
    for (int c = 0; c < 80; ++c) {  // 80 个类别（COCO 数据集）
        float score = sigmoid(data[(4+c)*8400 + p]);  // sigmoid → [0,1]
        if (score > maxScore) { maxScore = score; bestClass = c; }
    }

    // 不够自信就跳过
    if (maxScore < confThreshold) continue;  // confThreshold 默认 0.5

    // 提取框坐标（从 letterbox 坐标转回原图坐标）
    float cx = data[p] / scale;  // x 中心
    float cy = ...;              // y 中心
    float w  = ...;              // 宽度
    float h  = ...;              // 高度

    // 转成左上角+宽高的矩形
    Detection det;
    det.bbox = cv::Rect2f(cx - w/2, cy - h/2, w, h);
    det.confidence = maxScore;
    det.classId = bestClass;
    detections.push_back(det);
}

// 合并重叠的框（NMS）
keepIndices = nms(detections, iouThreshold);  // iouThreshold 默认 0.45

// 只保留"人"这个类别（COCO 里 person 是第 0 类）
detections.erase(remove_if(..., classId != 0), detections.end());
```

### 3.5 两个关键参数怎么调（15 分钟）

这两个参数直接影响检测效果，在 GUI 的"检测灵敏度"滑块后面：

| 参数 | 代码变量 | 默认值 | 含义 |
|------|---------|--------|------|
| 置信度阈值 | `confThreshold` | 0.5 | 模型有多确定才报告 |
| IoU 阈值 | `iouThreshold` | 0.45 | 重叠多少算同一个框 |

**调参指南**：

| 症状 | 诊断 | 调整 |
|------|------|------|
| 有人没检测到 | 置信度太高，把人漏了 | **降低** confThreshold（如 0.3） |
| 背景被当成人 | 置信度太低，误报 | **提高** confThreshold（如 0.7） |
| 同一个人画了多个框 | NMS 不够激进 | **降低** iouThreshold（如 0.3） |
| 紧挨着的两个人被合成一个框 | NMS 太激进 | **提高** iouThreshold（如 0.6） |

### 3.6 代码的实际调用链（10 分钟）

```
App::onDetect()                           // 用户点击"开始检测"
  ↓
m_yoloEngine->detect(image, conf, iou)    // 调用 YOLO 推理
  ↓ YoloDetector.cpp:detect()
  ├─ preprocess(image)                    // 缩放+填充+归一化
  ├─ m_net.forward(outputs)               // 神经网络推理（约 200ms）
  └─ postprocess(outputs, imgSize, conf, iou)
       ├─ 遍历 8400 个预测
       ├─ 筛选置信度 > confThreshold 的
       ├─ NMS 去重 (iouThreshold)
       └─ 返回 vector<Detection>          // 最终结果
  ↓
回到 App::onDetect()
  ├─ detections.size() → 人物数量
  └─ m_window->setPersonCount(3)
```

### 3.7 动手验证（10 分钟）

打开 `src/core/YoloDetector.cpp`，找到 `detect()` 函数，在返回之前加一行：

```cpp
// 在 return results; 之前添加
std::cout << "[DEBUG] 检测到 " << results.size() << " 个人物" << std::endl;
for (const auto& d : results) {
    std::cout << "  人物: 置信度=" << d.confidence
              << " 位置=(" << d.bbox.x << "," << d.bbox.y
              << "," << d.bbox.width << "," << d.bbox.height << ")"
              << std::endl;
}
```

重新编译运行，导入照片点击检测，观察控制台输出和 GUI 中显示的检测数量是否一致。

---

## 第 4 天：从检测框到精确轮廓 — Mask 生成

**功能需求**：检测到的只是一个矩形框，但人物不是矩形的。我们需要逐像素知道"这是人还是背景"。

### 4.1 检测框 vs 分割 Mask（10 分钟）

```
检测框（第 3 天得到的）：              分割 Mask（今天要得到的）：
┌────────────┐                       ┌────────────┐
│ ╭────────╮ │                       │ ╭🧍╮       │
│ │  🧍     │ │                       │ │/|\│       │
│ │ /|\     │ │ ← 框里包含了背景       │ │/ \│       │
│ │ / \     │ │                       │ ╰───╯       │
│ ╰────────╯ │                       └────────────┘
└────────────┘                       白色=人物 黑色=背景
```

Mask 是一张和原图同样大小的黑白图：
- 255（白色）= 这个像素是人物
- 0（黑色）= 这个像素是背景

### 4.2 YOLO 怎么生成 Mask（20 分钟）

YOLOv8-seg 模型输出包含两类信息：

```
outputs[0] = 检测结果 [1, 116, 8400]
    ↓ 每个检测除了框坐标和置信度，还有 32 个"mask 系数"

outputs[1] = mask 原型 [1, 32, 160, 160]
    ↓ 32 张 160×160 的"基础形状"
```

**生成 mask 的公式**（`generateMask()` 函数）：

```
对每个被检测到的人物：
    该人物的 mask = sigmoid( 原型1×系数1 + 原型2×系数2 + ... + 原型32×系数32 )

    = sigmoid( Σ prototype[k] × coeff[k] )
                      k=1..32
```

可以这样理解：
- 32 个"原型"是模型学到的 32 种基础形状（有点像字母的笔画）
- 32 个"系数"是这个具体人物"用了多少"每种形状
- 加权组合起来就是这个人的精确轮廓

### 4.3 核心代码精读（45 分钟）

打开 `src/core/YoloDetector.cpp`，找到 `generateMask()` 函数：

```cpp
cv::Mat generateMask(const cv::Size& imageSize,
                     const std::vector<Detection>& detections) {

    // 1. 创建一张和原图一样大的全黑图
    cv::Mat finalMask = cv::Mat::zeros(imageSize, CV_8UC1);

    // 2. 从缓存中读取上次推理时保存的 mask 原型
    int protoH = 160;  // 原型高度
    int protoW = 160;  // 原型宽度
    int numCoeffs = 32;  // 每个检测 32 个系数

    // 3. 对每个检测到的人物
    for (const auto& det : detections) {

        // a. 创建一张 160×160 的空白图
        cv::Mat personMask(protoH, protoW, CV_32FC1, 0.0f);

        // b. 累加：原型 × 系数
        for (int k = 0; k < numCoeffs; ++k) {
            for (int y = 0; y < protoH; ++y) {
                const float* protoRow = m_cachedProto.ptr<float>(0, k, y);
                float* maskRow = personMask.ptr<float>(y);
                float coeff = det.maskCoeffs[k];
                for (int x = 0; x < protoW; ++x) {
                    maskRow[x] += protoRow[x] * coeff;
                }
            }
        }

        // c. sigmoid 压缩到 [0, 1]，然后二值化
        for (int y = 0; y < protoH; ++y) {
            float* row = personMask.ptr<float>(y);
            for (int x = 0; x < protoW; ++x) {
                row[x] = 1.0f / (1.0f + std::exp(-row[x]));  // sigmoid
            }
        }
        cv::threshold(personMask, personMask, 0.5, 255, cv::THRESH_BINARY);

        // d. 把 160×160 的 mask 缩放到这个人物框的大小
        cv::Mat roiMask;
        cv::resize(personMask, roiMask,
            cv::Size(det.bbox.width, det.bbox.height));  // 缩放到人物实际大小

        // e. 贴到最终的 mask 图上（和已有 mask 做 OR）
        cv::Mat roi = finalMask(cv::Rect(det.bbox.x, det.bbox.y,
                                         det.bbox.width, det.bbox.height));
        cv::bitwise_or(roi, roiMask, roi);
    }

    return finalMask;
}
```

**关键细节**：
- `m_cachedProto` 是在 `detect()` 中缓存的——因为每次 `forward()` 的输出会被下次覆盖
- sigmoid 函数：`1/(1+e^(-x))`，把任意实数压缩到 [0,1]
- `bitwise_or`：多人重叠时，只要有一个人的 mask 就是 255

### 4.4 如果模型没有分割能力怎么办（15 分钟）

项目中做了兼容处理（`App.cpp` 的 `onDetect()` 中）：

```cpp
if (m_yoloEngine->getModelInfo().hasMask) {
    // 分割模型：生成精确 mask
    rawMask = m_yoloEngine->generateMask(m_currentImage.size(), detections);
} else {
    // 仅检测模型：用矩形框填充（粗但能用）
    rawMask = cv::Mat::zeros(m_currentImage.size(), CV_8UC1);
    for (const auto& det : detections) {
        cv::rectangle(rawMask, det.bbox, cv::Scalar(255), cv::FILLED);
    }
}
```

用方框填充只是一个 fallback，轮廓会是矩形而不是人形，所以**推荐使用分割模型（-seg 后缀）**。

### 4.5 代码调用链（15 分钟）

```
App::onDetect()
  ↓
  m_yoloEngine->detect(image, conf, iou)
  │   ↓ 内部缓存了 m_cachedProto（mask 原型）
  │   返回 vector<Detection>（含 maskCoeffs）
  ↓
  m_yoloEngine->generateMask(image.size(), detections)
  │   ↓ 使用 m_cachedProto + det.maskCoeffs
  │   ↓ 对每个检测：prototype × coeff → sigmoid → 二值化 → 缩放
  │   返回 cv::Mat（原图大小，CV_8UC1）
  ↓
  m_currentMask = 进一步处理（第 5 天会讲）
```

### 4.6 动手验证（15 分钟）

在 `App::onDetect()` 中，生成 mask 后添加：

```cpp
// 保存原始 mask 查看效果
cv::imwrite("debug_raw_mask.png", rawMask);
```

运行程序，检测一张照片，然后打开 `debug_raw_mask.png` 查看：
- 白色区域是否大致覆盖了人物
- 边缘是否有很多噪点（第 5 天解决）
- 人物内部是否有黑洞（第 5 天解决）

---

## 第 5 天：把 Mask"打磨"干净 — Segmentor 模块

**功能需求**：YOLO 直接输出的 mask 通常是"毛糙"的——边缘有锯齿、内部有细小孔洞、外部有孤立噪点。需要后处理清理。

### 5.1 原始 Mask 常见的问题（10 分钟）

```
YOLO 直接输出的 mask：              经过 Segmentor 处理后：
┌────────────────┐                 ┌────────────────┐
│   ████  ██     │ ← 孤立噪点       │   ████████     │
│  ████████░░    │                 │  ██████████    │
│  ████  ████    │ ← 内部孔洞       │  ██████████    │
│  █████████░    │                 │  ██████████    │
│  ██░░░░████    │ ← 边缘锯齿       │  ██████████    │
└────────────────┘                 └────────────────┘
```

### 5.2 形态学操作 — 怎么去噪和填洞（30 分钟）

形态学是两个基本操作：**腐蚀**（erode）和**膨胀**（dilate）。

```
腐蚀：白色区域向内缩小              膨胀：白色区域向外扩张
  原图      腐蚀后                    原图      膨胀后
████        ██                      ██        ████
████   →    ██                      ██   →    ████
  ██                                 ██        ████
```

把腐蚀和膨胀组合起来：

```
开运算 = 先腐蚀再膨胀                 闭运算 = 先膨胀再腐蚀
  效果：去掉小白点                     效果：填平小黑洞
████        ████                     ██░█       ████
██▓█   →    ████   (▓被消除了)       ██░█  →    ████  (░被填了)
████        ████                     ██░█       ████
```

**对照项目代码**（`src/core/Segmentor.cpp`）：

```cpp
// 开运算：去除噪点
//   参数 morphOpenKernel: 核大小（3/5/7），越大去噪越狠
cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE,
    cv::Size(params.morphOpenKernel, params.morphOpenKernel));
cv::morphologyEx(mask, mask, cv::MORPH_OPEN, kernel);

// 闭运算：填充空洞
//   参数 morphCloseKernel: 核大小（5/7/9），越大填洞越狠
kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE,
    cv::Size(params.morphCloseKernel, params.morphCloseKernel));
cv::morphologyEx(mask, mask, cv::MORPH_CLOSE, kernel);
```

**这个参数怎么调**：

| 参数 | 默认值 | 调大效果 | 调小效果 |
|------|--------|---------|---------|
| `morphOpenKernel` | 5 | 去除更多噪点，但可能吃掉手指等细节 | 保留细节，但有噪点残留 |
| `morphCloseKernel` | 7 | 填充更大孔洞 | 小孔洞残留 |
| `morphIterations` | 2 | 形态学操作重复执行，效果加倍 | 效果更轻 |

### 5.3 填充内部孔洞（15 分钟）

闭运算只能填小孔。对于大面积的内部空洞，用 flood fill 技巧：

```cpp
// 来自 Segmentor::fillMaskHoles()
// 思路：从图像外部的边缘开始填充背景，没被填充到的就是孔洞

// 1. 在 mask 周围加一圈 0
cv::copyMakeBorder(mask, padded, 1,1,1,1, BORDER_CONSTANT, Scalar(0));

// 2. 从 (0,0) 开始，把连通的所有背景像素标记为 128
cv::floodFill(padded, cv::Point(0, 0), cv::Scalar(128));

// 3. 还保持 0 的像素 = 被人物包围的内部孔洞 → 填充为 255
for (每个像素) {
    if (像素值 != 128 && 像素值 == 0) 像素值 = 255;
}
```

可视化：
```
填洞前：               flood fill 后：        填洞结果：
┌──────────┐          ┌──────────┐          ┌──────────┐
│  ██████  │          │128██████ │           │  ██████  │
│  ██  ██  │    →     │128██  ██ │     →    │  ██████  │
│  ██  ██  │          │128██  ██ │           │  ██████  │
│  ██████  │          │128██████ │           │  ██████  │
└──────────┘          └──────────┘          └──────────┘
  孔洞=0                                   孔洞被填为255
```

### 5.4 边缘平滑和去碎片（15 分钟）

```cpp
// 1. 边缘平滑：高斯模糊后重新二值化
cv::Mat smoothEdges(const cv::Mat& mask, float sigma) {
    cv::Mat blurred;
    cv::GaussianBlur(mask, blurred, cv::Size(0, 0), sigma);  // 模糊
    cv::threshold(blurred, result, 127, 255, cv::THRESH_BINARY); // 重新切
    return result;
}
// sigma 越大 → 边缘越平滑，但会损失细节

// 2. 移除小碎片
cv::Mat removeSmallRegions(const cv::Mat& mask, double minArea) {
    // 找所有轮廓
    findContours(mask, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
    // 只保留面积 >= minArea 的
    for (auto& c : contours) {
        if (contourArea(c) >= minArea) {
            drawContours(result, {c}, -1, Scalar(255), FILLED);
        }
    }
}
// minArea 默认 500 → 小于 500 像素的碎片被丢弃
```

### 5.5 完整的后处理管道（15 分钟）

```cpp
// Segmentor::process() — 把所有步骤串起来
cv::Mat process(const cv::Mat& rawMask, const Parameters& params) {
    // 步骤 1: 确保是二值图
    threshold(rawMask, mask, 127, 255, THRESH_BINARY);

    // 步骤 2: 开运算 → 去噪点
    morphologyEx(mask, mask, MORPH_OPEN, openKernel);

    // 步骤 3: 闭运算 → 填小孔
    morphologyEx(mask, mask, MORPH_CLOSE, closeKernel);

    // 步骤 4: flood fill → 填大孔
    fillMaskHoles(mask);

    // 步骤 5: 高斯模糊 → 平滑边缘
    GaussianBlur(mask, mask, ..., smoothSigma);

    // 步骤 6: 去掉小于 500 像素的碎片
    removeSmallRegions(mask, 500.0);

    return mask;
}
```

### 5.6 代码调用链（10 分钟）

```
App::onDetect()
  ↓
  rawMask = m_yoloEngine->generateMask(...)    ← 第 4 天的内容
  ↓
  Segmentor::Parameters segParams;
  segParams.morphOpenKernel = m_morphOpen;       // 5 (校准得到的值)
  segParams.morphCloseKernel = m_morphClose;     // 7
  segParams.morphIterations = m_morphIterations; // 2
  segParams.smoothSigma = 1.0f;
  ↓
  refinedMask = Segmentor::process(rawMask, segParams);
  ↓
  m_currentMask = refinedMask;  // 干净的二值 mask，可以用了
```

### 5.7 动手验证（25 分钟）

在 `App::onDetect()` 中添加对比保存：

```cpp
// 处理后处理之前
cv::imwrite("debug_before_segmentor.png", rawMask);

// 后处理之后
refinedMask = Segmentor::process(rawMask, segParams);
cv::imwrite("debug_after_segmentor.png", refinedMask);
```

对比两张图，观察：
- 噪点是否减少了
- 孔洞是否被填充了
- 边缘是否更平滑
- 有没有误删的人物部分

然后尝试修改参数看效果变化：
```cpp
// 实验 1：增大开运算核 → 看手指/头发等细节是否被吃掉
segParams.morphOpenKernel = 11;

// 实验 2：减小闭运算核 → 看孔洞是否残留
segParams.morphCloseKernel = 3;

// 实验 3：关闭填洞 → 看哪些图片有内部空洞
segParams.fillHoles = false;
```

---

## 第 6 天：画轮廓线 — Outliner 模块

**功能需求**：在原始照片上，用醒目的线条把人物的轮廓勾出来。

### 6.1 从 Mask 到轮廓线（15 分钟）

```
输入：refinedMask（二值图）         输出：轮廓叠加图
┌────────────────┐                ┌────────────────┐
│  ████████████  │                │ ╭────────────╮ │
│  ████████████  │     →         │ │  🧍         │ │
│  ████████████  │                │ │ /|\    🌳   │ │
│  ████████████  │                │ ╰────────────╯ │
└────────────────┘                └────────────────┘
 白色=人物区域                      绿色线条=人物轮廓
```

### 6.2 轮廓提取的核心函数（25 分钟）

打开 `src/core/Outliner.cpp`：

```cpp
ContourResult extractContours(const cv::Mat& mask, const Parameters& params) {

    // 第 1 步：从二值图找轮廓
    std::vector<std::vector<cv::Point>> allContours;
    cv::findContours(mask, allContours,
        cv::RETR_EXTERNAL,           // 只找最外层轮廓
        cv::CHAIN_APPROX_SIMPLE);    // 只保留拐点（不保留直线上的中间点）

    // 第 2 步：过滤太小的轮廓 + 平滑
    for (const auto& contour : allContours) {
        double area = cv::contourArea(contour);
        if (area < params.minArea) continue;  // 面积 < 500 像素 → 忽略

        // 用折线逼近，epsilon 控制平滑程度
        std::vector<cv::Point> approx;
        cv::approxPolyDP(contour, approx, params.smoothEpsilon, true);
        //                                    ↑ 越大轮廓越简化
        result.contours.push_back(approx);
    }

    return result;
}
```

**关键知识点**：

| 概念 | 代码 | 含义 |
|------|------|------|
| `findContours` | 从二值图提取轮廓点集 | 返回 `vector<vector<Point>>`：每个轮廓是一组点 |
| `RETR_EXTERNAL` | 只取最外层轮廓 | 忽略内部孔洞的轮廓 |
| `CHAIN_APPROX_SIMPLE` | 压缩水平/垂直/对角线段 | 直线段只保留端点 |
| `approxPolyDP` | 用更少的点逼近轮廓 | epsilon 越大 → 点越少 → 线条越简化 |
| `contourArea` | 计算轮廓面积 | 用于过滤小碎片 |

### 6.3 画线到原图上（15 分钟）

```cpp
// Outliner::drawContours
void drawContours(cv::Mat& image,
                  const std::vector<std::vector<cv::Point>>& contours,
                  const cv::Scalar& color, int thickness) {

    cv::drawContours(image, contours,
        -1,              // 画所有轮廓
        color,           // 线条颜色，默认 Scalar(0, 255, 0) 绿色
        thickness,       // 线宽，默认 3 像素
        cv::LINE_AA);    // 抗锯齿（边缘更平滑）
}
```

### 6.4 可调参数（10 分钟）

| 参数 | 代码位置 | 默认值 | 调大效果 | 调小效果 |
|------|---------|--------|---------|---------|
| 线宽 | `Outliner::Parameters::thickness` | 3 | 线更粗，更醒目 | 线更细，更精确 |
| 颜色 | `Outliner::Parameters::color` | 绿色 (0,255,0) | — | — |
| 最小面积 | `Outliner::Parameters::minArea` | 500 | 过滤更多碎片 | 保留小轮廓 |
| 平滑度 | `Outliner::Parameters::smoothEpsilon` | 1.0 | 轮廓更简化 | 轮廓更精细 |

**在 GUI 中的控制**：线宽可以通过控制面板的"轮廓线宽"滑块调节（1-10 像素）。

### 6.5 完整的轮廓生成调用链（15 分钟）

```cpp
// App::onDetect() 中的调用顺序：

// 1. 先画半透明绿色遮罩（让用户看到哪些区域被识别为人）
cv::Mat withOverlay = ImageUtils::createMaskOverlay(
    m_currentImage,          // 原图
    refinedMask,             // 干净的 mask
    0.25,                    // 遮罩透明度 25%（数值越大越不透明）
    cv::Scalar(0, 255, 0));  // 绿色

// 2. 提取轮廓
Outliner::Parameters outlineParams;
outlineParams.color = cv::Scalar(0, 255, 0);
outlineParams.thickness = m_window->getOutlineThickness();  // GUI 滑块值
outlineParams.minArea = 500.0;
outlineParams.smoothEpsilon = 1.0;

auto contourResult = Outliner::extractContours(refinedMask, outlineParams);

// 3. 画轮廓线
Outliner::drawContours(withOverlay, contourResult.contours,
    outlineParams.color, outlineParams.thickness);

// 4. 传给 GUI 显示
m_window->setOutlinedImage(withOverlay);
```

### 6.6 动手验证（15 分钟）

修改线宽看效果：
```cpp
// 实验：不同线宽对比
outlineParams.thickness = 1;   // 非常细
outlineParams.thickness = 10;  // 非常粗
```

修改颜色：
```cpp
// 改为红色轮廓
outlineParams.color = cv::Scalar(0, 0, 255);
```

---

## 第 7 天：去掉背景 — BackgroundRemover 模块

**功能需求**：把照片中的人物提取出来，放到白色背景上。

### 7.1 背景去除是怎么做的（10 分钟）

原理非常简单：用 mask 做"模具"，把人物从原图上扣下来。

```
原图：                Mask：                结果：
┌──────────┐        ┌──────────┐          ┌──────────┐
│  🧍       │        │  ████    │          │  🧍       │
│ /|\  🌳  │   +    │  ████    │    =    │ /|\       │
│ / \      │        │  ████    │          │ / \       │
└──────────┘        └──────────┘          └──────────┘
                    白色=保留              白色背景替代了原背景
                    黑色=丢弃
```

### 7.2 核心代码（15 分钟）

打开 `src/core/BackgroundRemover.cpp`：

```cpp
cv::Mat remove(const cv::Mat& original, const cv::Mat& mask,
               const Parameters& params) {

    // 1. 创建一张和原图一样大的纯色背景
    cv::Mat result(original.size(), original.type(), params.bgColor);
    //                                                      ↑ 默认白色

    // 2. 把原图中 mask 标记为 255 的区域复制到结果图上
    original.copyTo(result, mask);
    //        ↑ 源     ↑ 目标   ↑ 只有 mask 非零的像素会被复制

    return result;
}
```

**核心就两句代码**。`copyTo` 的带 mask 版本自动完成了"选择性复制"。

### 7.3 边缘羽化 — 让过渡更自然（15 分钟）

直接用硬边缘的 mask，人物边缘会有明显的"刀切"感。羽化让边缘半透明过渡：

```cpp
cv::Mat featherEdges(const cv::Mat& mask, int pixels) {
    if (pixels <= 0) return mask.clone();

    // 对 mask 做高斯模糊 → 边缘从 255 渐变到 0
    cv::Mat blurred;
    cv::GaussianBlur(mask, blurred,
        cv::Size(pixels * 2 + 1, pixels * 2 + 1),  // 核大小
        0);                                          // sigma 自动计算

    return blurred;
    // 模糊后的 mask 不再是纯 0/255，在边缘有渐变值
    // copyTo 就会产生半透明效果
}
```

```
硬边缘 mask：          羽化 mask (pixels=3)：    羽化效果：
0 0 255 255 255      0 30 180 240 255       边缘像素是原图和背景的混合
0 0 255 255 255  →   0 30 180 240 255   →   看起来更自然
0 0 255 255 255      0 30 180 240 255
```

### 7.4 模糊背景效果（10 分钟）

另一个选项：不替换为纯色，而是把背景模糊化（类似"人像模式"）：

```cpp
cv::Mat blurBackground(const cv::Mat& original, const cv::Mat& mask,
                        int blurKernel) {
    // 1. 高斯模糊整张原图
    cv::Mat blurred;
    cv::GaussianBlur(original, blurred, cv::Size(blurKernel, blurKernel), 0);

    // 2. 人物区域保持清晰（从原图复制），背景保持模糊
    cv::Mat result = blurred.clone();
    original.copyTo(result, mask);

    return result;
}
// blurKernel 越大 → 背景越模糊（21 = 很强的模糊效果）
```

### 7.5 可调参数（10 分钟）

| 参数 | 默认值 | 含义 |
|------|--------|------|
| `bgColor` | 白色 (255,255,255) | 替换背景的颜色，BGR 格式 |
| `featherPixels` | 1 | 羽化像素数，0=不羽化 |
| `blurKernel` | 21 | 背景模糊程度（越大越模糊） |

### 7.6 完整调用链（15 分钟）

```cpp
// App::onDetect() 中的调用：

BackgroundRemover::Parameters bgParams;
bgParams.bgColor = cv::Scalar(255, 255, 255);  // 白色背景
bgParams.featherPixels = 1;                      // 轻微羽化

m_bgRemovedResult = BackgroundRemover::remove(
    m_currentImage,    // 原图
    refinedMask,       // 干净的 mask
    bgParams);

m_window->setBackgroundRemovedImage(m_bgRemovedResult);
```

### 7.7 动手验证（10 分钟）

```cpp
// 实验 1：改成蓝色背景
bgParams.bgColor = cv::Scalar(255, 0, 0);  // BGR 的蓝色

// 实验 2：增大羽化
bgParams.featherPixels = 5;

// 实验 3：试模糊背景
cv::Mat blurResult = BackgroundRemover::blurBackground(
    m_currentImage, refinedMask, 31);
cv::imwrite("debug_blur_bg.jpg", blurResult);
```

---

## 第 8 天：界面是怎么搭建的 — ImGui 基础和 MainWindow

**功能需求**：用户需要一个图形界面来操作，而不是命令行。

### 8.1 Dear ImGui 是什么（15 分钟）

ImGui 是一个**即时模式**的 GUI 库。它的工作方式和传统 GUI 完全不同：

```cpp
// 传统 GUI（比如 Qt）：你先创建对象，然后对象一直存在
Button* btn = new Button("确定");
btn->onClick = []{ ... };

// ImGui（即时模式）：每帧都在 if 里判断按钮状态
if (ImGui::Button("确定")) {
    // 如果这一帧按钮被点击了，执行这里
}
```

"即时模式"的含义：**没有持久的 UI 对象**。每一帧（每秒 60 帧），所有 UI 代码都重新执行一遍。

**这对我们意味着什么**：写 UI 代码就像写普通逻辑一样，不用管理控件生命周期。

### 8.2 程序的主循环（20 分钟）

打开 `src/gui/MainWindow.cpp`，找到 `run()` 和 `render()`：

```cpp
// 主循环：只要窗口没关，就不停画帧
void MainWindow::run() {
    while (!glfwWindowShouldClose(m_window)) {
        glfwPollEvents();        // 处理鼠标、键盘事件
        render();                // 画一帧
        glfwSwapBuffers(m_window); // 显示出来
    }
}

// 每帧画什么
void MainWindow::render() {
    // 1. 告诉 ImGui "新的一帧开始了"
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // 2. 创建全屏容器
    ImGui::Begin("##MainDockSpace");

    renderMenuBar();         // 顶部菜单
    renderControlPanel();    // 左侧控制面板
    ImGui::SameLine();       // 不换行！下一个放到右边
    renderImagePanel();      // 右侧图像显示
    renderLogPanel();        // 底部日志
    renderStatusBar();       // 状态栏

    ImGui::End();

    renderDialogs();         // 弹出对话框

    // 3. 把这一帧的 UI 提交给 GPU 渲染
    ImGui::Render();
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
```

**关键**：`renderControlPanel()`、`renderImagePanel()` 等函数每帧都被调用一次。你不需要手动"刷新"，改数据后下一帧自动反映。

### 8.3 控制面板的按钮和控件（40 分钟）

打开 `renderControlPanel()`，看每个控件的代码：

```cpp
// === 单选按钮 ===
if (ImGui::RadioButton("使用模式（人物勾选）", m_mode == AppMode::Inference)) {
    m_mode = AppMode::Inference;  // 被选中时执行
}
// 参数2 = 这个按钮当前是否选中。同一组 RadioButton 只有第一个满足条件的会被选中。

// === 滑动条 ===
ImGui::SliderFloat("##Sensitivity", &m_sensitivity, 0.1f, 0.9f, "%.2f");
//      标签(##开头=隐藏)  变量指针  最小值  最大值  显示格式(两位小数)
// 滑动条被拖动时，m_sensitivity 实时更新。不需要事件处理。

// === 复选框 ===
ImGui::Checkbox("轮廓勾选", &m_outliningEnabled);
// 点击切换 m_outliningEnabled 的 true/false

// === 按钮 ===
if (ImGui::Button("📁  导入图片", ImVec2(-1, 36))) {
    // 按钮被点击了！
    m_fileDialogOpen = true;
}
// ImVec2(-1, 36): 宽度=-1(自动撑满), 高度=36 像素
// 按钮返回 true 仅在被点击的那一帧

// === 禁用状态 ===
if (!hasImage) ImGui::BeginDisabled();  // 下面的控件变灰不可点击
// ... 按钮 ...
if (!hasImage) ImGui::EndDisabled();

// === 进度条 ===
ImGui::ProgressBar(m_progress, ImVec2(150, 0));  // m_progress ∈ [0,1]
```

### 8.4 GUI 和业务逻辑怎么通信（25 分钟）

GUI 层不应该知道"检测人物"是怎么做到的，App 层也不应该知道按钮长什么样。它们通过**回调函数**通信：

```cpp
// === MainWindow.h 中定义回调类型 ===
using ImportCallback = std::function<std::vector<std::string>()>;
using DetectCallback = std::function<void()>;
ImportCallback m_importCallback;
DetectCallback m_detectCallback;

// === App.cpp 中注册回调（告诉 GUI "点击时找我"） ===
m_window->setImportCallback([this]() { return onImportImage(); });
m_window->setDetectCallback([this]() { onDetect(); });
// lambda 表达式 [this]() { ... } 的意思是：捕获 this，调用 App 的方法

// === MainWindow.cpp 中触发（按钮点击时调用） ===
if (ImGui::Button("开始检测")) {
    if (m_detectCallback) {
        m_detectCallback();  // → 调用 App::onDetect()
    }
}
```

**为什么要这样做**：如果直接在 `MainWindow.cpp` 中写检测逻辑，以后想换一种检测算法就得改 GUI 代码。用回调解耦后，改算法只需改 `App.cpp`，GUI 不需要知道。

### 8.5 中文显示怎么实现（10 分钟）

```cpp
// 1. 源文件中的字符串用 u8 前缀
string text = u8"人物勾选系统";

// 2. 加载中文字体文件
io.Fonts->AddFontFromFileTTF(
    "C:/Windows/Fonts/msyh.ttc",  // 微软雅黑
    16.0f,                         // 字号
    nullptr,
    io.Fonts->GetGlyphRangesChineseFull());  // 加载全部中文字形

// 3. CMakeLists.txt 中确保 MSVC 用 UTF-8 编译
target_compile_options(... /utf-8)
```

### 8.6 动手验证（10 分钟）

在主控制面板加一个新按钮：

```cpp
// 在 renderControlPanel() 的 Inference 模式中添加
ImGui::Separator();
if (ImGui::Button("🧪  测试按钮", ImVec2(-1, 36))) {
    addLogInfo("你点击了测试按钮！当前灵敏度 = " +
               std::to_string(m_sensitivity));
}
```

重新编译，运行，点击测试按钮，观察日志输出。

---

## 第 9 天：在 GUI 中显示图片 — OpenGL 纹理和图像切换

**功能需求**：让检测结果在 GUI 窗口中显示出来，支持原图/轮廓图/去背图的切换，按 Ctrl 临时对比原图。

### 9.1 图片怎么显示在 ImGui 中（20 分钟）

ImGui 不直接处理图片渲染。它把渲染交给 OpenGL。所以需要：
1. 把 `cv::Mat` 转成 OpenGL 纹理（GPU 内存中的图片）
2. 用 `ImGui::Image()` 把纹理画到窗口里

```cpp
// 步骤 1: 创建 OpenGL 纹理（只需要做一次）
GLuint createGLTexture(const cv::Mat& image) {
    // OpenCV 是 BGR，OpenGL 需要 RGB → 先转换
    cv::Mat rgb;
    cv::cvtColor(image, rgb, cv::COLOR_BGR2RGB);
    cv::flip(rgb, rgb, 0);  // OpenGL 坐标系的 Y 轴和图片相反 → 翻转

    GLuint texId;
    glGenTextures(1, &texId);               // 让 GPU 分配一个纹理 ID
    glBindTexture(GL_TEXTURE_2D, texId);    // 绑定这个纹理

    // 设置纹理参数
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);  // 缩小时线性插值
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);  // 放大时线性插值

    // 上传像素数据到 GPU
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB,
        rgb.cols, rgb.rows, 0, GL_RGB, GL_UNSIGNED_BYTE, rgb.data);

    return texId;
}

// 步骤 2: 在 ImGui 中显示纹理
ImGui::Image(
    (ImTextureID)(intptr_t)texId,    // 纹理 ID
    ImVec2(displayW, displayH)       // 显示大小
);
```

### 9.2 视图切换逻辑（30 分钟）

打开 `renderImagePanel()`：

```cpp
// 根据当前视图模式决定显示哪个纹理
GLuint texToShow = 0;

if (m_showOriginal) {  // Ctrl 键被按下 → 强制显示原图
    texToShow = m_texOriginal;
} else {
    switch (m_viewMode) {
    case ViewMode::Original:
        texToShow = m_texOriginal;
        break;
    case ViewMode::Outlined:
        texToShow = m_texOutlined;    // 如果还没生成就显示原图
        break;
    case ViewMode::BackgroundRemoved:
        texToShow = m_texBgRemoved;
        break;
    case ViewMode::Comparison:
        // 特殊处理：左右各显示一半
        break;
    }
}

// 缩放图片以适应显示区域
float scaleW = availableWidth / image.cols;
float scaleH = availableHeight / image.rows;
float scale = std::min(scaleW, scaleH);

ImGui::Image((ImTextureID)(intptr_t)texToShow,
    ImVec2(image.cols * scale, image.rows * scale));
```

**Ctrl 键检测**：
```cpp
// 在 render() 的开头检测
m_showOriginal = ImGui::IsKeyDown(ImGuiKey_LeftCtrl) ||
                 ImGui::IsKeyDown(ImGuiKey_RightCtrl);
```

### 9.3 纹理更新机制（15 分钟）

当检测完成后，新的结果图需要更新到 GPU：

```cpp
void MainWindow::setOutlinedImage(const cv::Mat& image) {
    m_outlinedImage = image.clone();

    if (m_texOutlined) {
        // 纹理已存在 → 更新内容
        updateGLTexture(m_texOutlined, m_outlinedImage);
    } else {
        // 纹理不存在 → 创建新的
        m_texOutlined = createGLTexture(m_outlinedImage);
    }
}
```

### 9.4 对比视图的实现（15 分钟）

```cpp
// 左右对比模式
if (m_viewMode == ViewMode::Comparison) {
    float halfWidth = (availableWidth - 20) / 2;

    // 左侧：原图
    ImGui::Text("原图");
    float leftScale = halfWidth / m_originalImage.cols;
    ImGui::Image((ImTextureID)(intptr_t)m_texOriginal,
        ImVec2(halfWidth, m_originalImage.rows * leftScale));

    ImGui::SameLine();  // 不换行！

    // 右侧：检测结果
    ImGui::Text("检测结果");
    cv::Mat result = m_outlinedImage.empty() ? m_bgRemovedImage : m_outlinedImage;
    float rightScale = halfWidth / result.cols;
    ImGui::Image((ImTextureID)(intptr_t)m_texOutlined,
        ImVec2(halfWidth, result.rows * rightScale));
}
```

### 9.5 动手验证（10 分钟）

在主窗口的 `render()` 中找图像显示区，观察：
1. 首次加载图片前，图像区域显示什么
2. 加载图片后，原图纹理什么时候创建的
3. 检测完成后，`setOutlinedImage` 更新了哪个纹理
4. 按 Ctrl 时，`m_showOriginal` 怎么影响显示

---

## 第 10 天：导出和文件组织 — ExportManager

**功能需求**：把处理结果保存到磁盘，自动创建"勾选人物导出"文件夹，用合理的命名避免覆盖。

### 10.1 导出管道的设计（15 分钟）

```
一次检测产生 3 种输出：
┌─────────────────┐
│ 轮廓叠加图        │ → {原文件名}_outlined_{时间戳}.jpg
│ 背景去除图        │ → {原文件名}_cutout_{时间戳}.jpg
│ 分割 mask (PNG)  │ → {原文件名}_mask_{时间戳}.png
└─────────────────┘
        ↓
    全部保存到 勾选人物导出/
```

### 10.2 核心代码（30 分钟）

打开 `src/export/ExportManager.cpp`：

```cpp
std::string exportSingleResult(const ExportItem& item) {

    // 1. 确定输出目录路径
    std::string outDir = baseDir + "/勾选人物导出/";

    // 2. 如果目录不存在，创建它
    if (!std::filesystem::exists(outDir)) {
        std::filesystem::create_directories(outDir);
    }

    // 3. 生成不重复的文件名
    std::string baseName = getBaseName(item.originalFilename);
    // "D:/photos/vacation.jpg" → "vacation"

    std::string timestamp = "20260724_143022";
    // 年-月-日_时-分-秒，确保每次导出不覆盖之前的

    // 4. 保存轮廓叠加图
    if (!item.outlinedImage.empty()) {
        std::string path = outDir + baseName + "_outlined_" + timestamp + ".jpg";
        cv::imwrite(path, item.outlinedImage,
            {cv::IMWRITE_JPEG_QUALITY, 95});  // 质量 95%
    }

    // 5. 保存背景去除图
    if (!item.backgroundRemovedImage.empty()) {
        std::string path = outDir + baseName + "_cutout_" + timestamp + ".jpg";
        cv::imwrite(path, item.backgroundRemovedImage,
            {cv::IMWRITE_JPEG_QUALITY, 95});
    }

    // 6. 保存 mask（PNG 格式，无损压缩）
    if (!item.mask.empty()) {
        std::string path = outDir + baseName + "_mask_" + timestamp + ".png";
        cv::imwrite(path, item.mask,
            {cv::IMWRITE_PNG_COMPRESSION, 3});  // 压缩级别 3
    }
}
```

### 10.3 导出时机和触发（15 分钟）

```
用户点击 [导出结果]
  ↓
MainWindow 检测到按钮被点击
  ↓
m_exportCallback() → App::onExport()
  ↓
检查是否有结果可导出
  if (m_outlinedResult.empty() && m_bgRemovedResult.empty()) {
      显示错误对话框："没有可导出的结果"
      return;
  }
  ↓
组装 ExportItem
  item.originalFilename = m_currentImagePath;
  item.outlinedImage = m_outlinedResult;
  item.backgroundRemovedImage = m_bgRemovedResult;
  item.mask = m_currentMask;
  ↓
ExportManager::exportSingleResult(item, m_baseDir)
  ↓
显示成功对话框："结果已保存到 勾选人物导出/"
```

### 10.4 批量导出（15 分钟）

项目中预留了批量导出接口：

```cpp
std::vector<std::string> exportResults(
    const std::vector<ExportItem>& items,
    std::function<void(int, int)> progressCallback) {

    std::vector<std::string> files;
    for (int i = 0; i < items.size(); ++i) {
        std::string path = exportSingleResult(items[i]);
        if (!path.empty()) files.push_back(path);

        if (progressCallback) {
            progressCallback(i + 1, items.size());  // 报告进度
        }
    }
    return files;
}
```

这个接口可以在添加"批量处理"功能时直接使用。

### 10.5 动手验证（15 分钟）

1. 运行程序，导入照片 → 检测 → 导出
2. 检查 `勾选人物导出/` 文件夹中生成的三个文件
3. 再次导出同一张照片，观察时间戳变化 → 不会覆盖之前的
4. 修改 `IMWRITE_JPEG_QUALITY` 从 95 改为 50，观察文件大小变化

---

## 第 11 天：训练素材库 — DataManager 模块

**功能需求**：收集参考图片对（原图 + 精确人物切图），为参数校准做准备。

### 11.1 素材库是干什么的（10 分钟）

```
校准的输入：
┌──────────────────────────────┐
│  原图 (training_data/original/)  │  +  │  精确切图 (training_data/masks/)  │
│  ┌────────────┐                 │     │  ┌────────────┐                    │
│  │  🧍         │                 │     │  │  ████      │                    │
│  │ /|\   🌳   │                 │     │  │  ████      │                    │
│  └────────────┘                 │     │  └────────────┘                    │
└──────────────────────────────┘     └──────────────────────────────┘

校准器用"原图"跑检测，把得到的 mask 和"精确切图"比较，
越接近越好 → 找到使得两者最接近的参数组合。
```

### 11.2 核心代码：文件扫描和匹配（30 分钟）

打开 `src/training/DataManager.cpp`：

```cpp
int DataManager::scan() {
    m_pairs.clear();

    // 1. 收集 original/ 中所有图片
    std::vector<path> originalFiles;
    for (auto& entry : directory_iterator(m_originalDir)) {
        if (entry is .jpg or .png or .bmp) {
            originalFiles.push_back(entry.path());
        }
    }

    // 2. 收集 masks/ 中所有图片
    std::vector<path> maskFiles;
    for (auto& entry : directory_iterator(m_maskDir)) {
        if (entry is .jpg or .png or .bmp) {
            maskFiles.push_back(entry.path());
        }
    }

    // 3. 自动匹配：找同名的原图和 mask
    for (auto& orig : originalFiles) {
        std::string origName = orig.stem().string();  // "photo_001"

        for (auto& mask : maskFiles) {
            std::string maskName = mask.stem().string();  // "photo_001_mask"

            if (maskName == origName ||             // 完全同名
                maskName.find(origName) == 0) {     // 前缀匹配

                ReferencePair pair;
                pair.originalPath = orig.string();
                pair.maskPath = mask.string();
                m_pairs.push_back(pair);
                break;  // 匹配到一个就停止
            }
        }
    }

    return m_pairs.size();
}
```

**匹配规则**：`photo_001.jpg` 可以匹配：
- `photo_001.png`（完全同名）
- `photo_001_mask.png`（前缀匹配）

### 11.3 加载配对图片（15 分钟）

```cpp
int DataManager::loadAll(int maxPairs) {
    for (auto& pair : m_pairs) {
        // 加载原图（彩色）
        pair.originalImage = cv::imread(pair.originalPath, cv::IMREAD_COLOR);
        // 加载 mask（灰度）
        pair.maskImage = cv::imread(pair.maskPath, cv::IMREAD_GRAYSCALE);

        if (pair.originalImage.empty() || pair.maskImage.empty()) {
            continue;  // 加载失败就跳过
        }

        // 确保 mask 尺寸和原图一致（resize 如果不同）
        if (pair.maskImage.size() != pair.originalImage.size()) {
            cv::resize(pair.maskImage, pair.maskImage,
                pair.originalImage.size());
        }

        // 确保 mask 是严格的 0/255 二值图
        cv::threshold(pair.maskImage, pair.maskImage, 127, 255, cv::THRESH_BINARY);

        pair.loaded = true;
    }
}
```

### 11.4 如何准备素材（15 分钟）

用户需要手动制作参考图片对：

```
工具：Photoshop / GIMP / 美图秀秀

步骤：
1. 打开一张人物照片
2. 用"快速选择工具"或"魔棒工具"选中人物
3. 将选中区域填充为纯白色
4. 反选 → 填充为纯黑色
5. 保存为 PNG 格式，放入 training_data/masks/
6. 原图放入 training_data/original/
```

**建议**：
- 准备 5-10 组就够了
- 覆盖不同场景（室内/室外、单人/多人）
- Mask 图质量越高，校准效果越好

### 11.5 动手验证（10 分钟）

```cpp
// 独立测试 DataManager
Training::DataManager dm("training_data/original", "training_data/masks");
int count = dm.scan();
std::cout << "找到 " << count << " 组参考图片" << std::endl;

int loaded = dm.loadAll();
std::cout << "成功加载 " << loaded << " 组" << std::endl;

for (const auto& pair : dm.getPairs()) {
    if (pair.loaded) {
        std::cout << pair.name << ": "
                  << pair.originalImage.cols << "x"
                  << pair.originalImage.rows << std::endl;
    }
}
```

---

## 第 12 天：参数校准 — Calibrator 模块

**功能需求**：自动找到最适合当前使用场景的后处理参数组合。

### 12.1 校谁、怎么校（15 分钟）

校准的目标是找到这 5 个参数的最优值：

```
参数搜索空间：
┌─────────────────┬──────────────────────┬─────┐
│ 参数             │ 候选值                │ 组合 │
├─────────────────┼──────────────────────┼─────┤
│ confThreshold   │ 0.3, 0.4, 0.5, 0.6, 0.7 │  5  │
│ iouThreshold    │ 0.3, 0.4, 0.5, 0.6       │  4  │
│ morphOpenKernel │ 3, 5, 7                  │  3  │
│ morphCloseKernel│ 5, 7, 9                  │  3  │
│ morphIterations │ 1, 2                     │  2  │
├─────────────────┼──────────────────────┼─────┤
│ 总组合数         │                      │ 360 │
└─────────────────┴──────────────────────┴─────┘
```

对 360 种参数组合，每种都在所有参考图片上测试，计算平均 IoU，选最高的。

### 12.2 IoU — 怎么衡量"像不像"（15 分钟）

IoU = Intersection over Union = 交集 / 并集

```
预测 Mask：        真实 Mask：        交集：             并集：
┌──────────┐      ┌──────────┐      ┌──────────┐      ┌──────────┐
│ ████     │      │ ██████   │      │ ████     │      │ ██████   │
│ ████     │      │ ██████   │      │ ████     │      │ ██████   │
│ ████     │      │   ████   │      │   ████   │      │ ██████   │
└──────────┘      └──────────┘      └──────────┘      └──────────┘
  预测大了                             重叠部分            合并区域

IoU = 交集面积 / 并集面积 = 约 0.67
```

```cpp
double computeIoU(const cv::Mat& pred, const cv::Mat& gt) {
    cv::Mat intersection, unionMat;
    cv::bitwise_and(pred, gt, intersection);  // 都是 255 的像素
    cv::bitwise_or(pred, gt, unionMat);       // 至少一个是 255 的像素

    return countNonZero(intersection) / countNonZero(unionMat);
    // IoU ∈ [0, 1]，越接近 1 越好
}
```

### 12.3 核心代码：网格搜索（35 分钟）

打开 `src/training/Calibrator.cpp`：

```cpp
CalibrationResult calibrate(originalImages, groundTruthMasks) {
    CalibrationResult result;

    // 定义搜索范围
    float confs[] = {0.3, 0.4, 0.5, 0.6, 0.7};
    float ious[]  = {0.3, 0.4, 0.5, 0.6};
    int opens[]   = {3, 5, 7};
    int closes[]  = {5, 7, 9};
    int iters[]   = {1, 2};

    // 五重循环 = 网格搜索
    for (float conf : confs) {
    for (float iou  : ious) {
    for (int open   : opens) {
    for (int close  : closes) {
    for (int iter   : iters) {

        double totalIoU = 0.0;
        int numPairs = 0;

        // 在当前参数下，对每张参考图片测试
        for (size_t i = 0; i < originalImages.size(); ++i) {
            // 跑推理
            cv::Mat rawMask = m_inferFn(originalImages[i], conf, iou);

            // 跑后处理
            cv::Mat refined = m_postProcessFn(rawMask, open, close, iter);

            // 和 ground truth 对比
            double iou = computeIoU(refined, groundTruthMasks[i]);
            totalIoU += iou;
            numPairs++;
        }

        double avgIoU = totalIoU / numPairs;

        // 发现更好的参数 → 更新最优值
        if (avgIoU > result.bestAvgIoU) {
            result.bestAvgIoU = avgIoU;
            result.bestConfThreshold = conf;
            result.bestIouThreshold = iou;
            result.bestMorphOpen = open;
            result.bestMorphClose = close;
            result.bestMorphIterations = iter;
        }
    }}}}}

    return result;
}
```

**复杂度分析**：360 种组合 × 10 张参考图 × 每张约 200ms 推理 = 约 12 分钟。实际项目中限制参考图为 20 张以内，校准时间在 1-3 分钟。

### 12.4 结果保存和加载（15 分钟）

```cpp
// 保存为 JSON
bool saveToJson(const CalibrationResult& result, const std::string& path) {
    json j;
    j["bestConfThreshold"] = result.bestConfThreshold;
    j["bestIouThreshold"] = result.bestIouThreshold;
    j["bestMorphOpen"] = result.bestMorphOpen;
    j["bestMorphClose"] = result.bestMorphClose;
    j["bestMorphIterations"] = result.bestMorphIterations;
    j["bestAvgIoU"] = result.bestAvgIoU;

    std::ofstream file(path);
    file << j.dump(2);  // 缩进 2 空格
    return true;
}

// 加载
CalibrationResult loadFromJson(const std::string& path) {
    std::ifstream file(path);
    json j = json::parse(file);
    CalibrationResult r;
    r.bestConfThreshold = j["bestConfThreshold"].get<float>();
    // ...
    return r;
}
```

**加载时机**：`App::initialize()` 中，程序启动时：
```cpp
if (std::filesystem::exists("training_data/calibration.json")) {
    auto cr = Calibrator::loadFromJson("training_data/calibration.json");
    m_confThreshold = cr.bestConfThreshold;  // 覆盖默认值
    m_iouThreshold = cr.bestIouThreshold;
    // ...
}
```

### 12.5 动手验证（10 分钟）

查看 `training_data/calibration.json` 的内容（如果还不存在，先运行一次校准），理解每个字段的含义。尝试手动修改这个文件中的值，重启程序，看检测行为是否变化。

---

## 第 13 天：反馈系统 — 让用户修正不满意的地方

**功能需求**：当检测结果不完美时，用户可以在另一个独立窗口中手动修正，修正结果反馈给训练系统。

### 13.1 为什么反馈是"独立功能"（10 分钟）

```
主流程：导入 → 检测 → 导出          （直线，结果好就直接用）
反馈流程：检测 → 不满意 → 打开反馈窗口 → 手动修正 → 保存 → 加入素材库
                ↑ 独立的、不阻塞主流程
```

设计意图：
- 反馈不影响主流程的速度和简洁性
- 反馈数据积累后 → 重新校准 → 参数优化 → 以后检测质量提升

### 13.2 反馈窗口的核心逻辑（40 分钟）

打开 `src/gui/FeedbackDialog.cpp`：

```cpp
// 打开反馈窗口时，传入当前的原图和检测 mask
void open(State& state, const cv::Mat& original, const cv::Mat& mask,
          const std::string& imagePath) {
    state.isOpen = true;
    state.originalImage = original.clone();
    state.originalMask = mask.clone();       // ← 保留原始检测结果
    state.correctedMask = mask.clone();       // ← 用户会修改这个
    state.brushSize = 10;
    state.brushMode = BrushMode::Add;         // 默认：添加模式
}

// 渲染反馈窗口
void render(State& state) {
    ImGui::Begin("意见反馈 - 手动修正", &state.isOpen);

    // === 画笔模式切换 ===
    ImGui::RadioButton("🟢 添加人物区域", state.brushMode == BrushMode::Add);
    ImGui::RadioButton("🔴 移除人物区域", state.brushMode == BrushMode::Remove);

    // === 画笔大小 ===
    ImGui::SliderInt("##BrushSize", &state.brushSize, 1, 80);

    // === 撤销 ===
    if (ImGui::Button("恢复到原始检测")) {
        state.correctedMask = state.originalMask.clone();
    }

    // === 全部填充/清除 ===
    if (ImGui::Button("全部填充为人物")) {
        state.correctedMask = cv::Mat(size, CV_8UC1, cv::Scalar(255));
    }

    // === 备注 ===
    ImGui::InputTextMultiline("##Notes", state.notesBuffer, 512);

    // === 保存反馈 ===
    if (ImGui::Button("💾  保存反馈")) {
        FeedbackRecord record;
        record.originalMask = state.originalMask;
        record.correctedMask = state.correctedMask;
        record.notes = state.notesBuffer;
        state.onSave(record);  // → App::onFeedbackSave()
        state.isOpen = false;
    }

    ImGui::End();
}
```

### 13.3 画笔的实现原理（15 分钟）

```
画笔 = 在 correctedMask 上以鼠标坐标为中心画一个白色或黑色的圆

添加模式（BrushMode::Add）：
    mask 上对应位置画白色圆 → 标记为人物区域

移除模式（BrushMode::Remove）：
    mask 上对应位置画黑色圆 → 标记为背景区域

核心操作：
cv::circle(mask, cv::Point(mouseX, mouseY), brushSize,
    brushMode == Add ? Scalar(255) : Scalar(0),
    cv::FILLED, cv::LINE_AA);
```

### 13.4 反馈怎么改进后续检测（15 分钟）

```cpp
void App::onFeedbackSave(const FeedbackRecord& record) {
    // 1. 保存到反馈记录目录
    cv::imwrite("feedback_data/corrected_mask_" + timestamp + ".png",
                record.correctedMask);

    // 2. 同时复制到素材库！这是关键
    cv::imwrite("training_data/original/" + photoName + ".jpg",
                m_currentImage);
    cv::imwrite("training_data/masks/" + photoName + "_corrected.png",
                record.correctedMask);

    // 用户的人工修正变成了新的"精确切图"，
    // 下次运行校准时会被纳入优化
}
```

**闭环**：
```
检测 → 不满意 → 反馈修正 → 加入素材库 → 素材库增长
    ↓
重新校准 → 参数改进 → 未来检测更好 → 减少不满意
```

### 13.5 动手验证（10 分钟）

1. 检测一张照片
2. 点击"意见反馈"，观察反馈窗口的布局
3. 尝试切换画笔模式、改变画笔大小
4. 点击"保存反馈"，检查 `training_data/original/` 和 `training_data/masks/` 是否有新文件

---

## 第 14 天：App 主控 — 把所有模块串起来

**目标**：理解 App 类如何协调所有模块，形成完整的事件驱动流程。

### 14.1 App 是总指挥（15 分钟）

打开 `src/App.h` 和 `src/App.cpp`。App 类拥有所有模块的实例：

```cpp
class App {
    // 核心算法
    unique_ptr<YoloDetector::Engine> m_yoloEngine;   // AI 推理

    // 界面
    unique_ptr<MainWindow> m_window;                  // GUI

    // 训练
    unique_ptr<Training::DataManager> m_dataManager;  // 素材库
    unique_ptr<Training::Calibrator> m_calibrator;    // 校准器

    // 运行时参数（可被校准修改）
    float m_confThreshold = 0.5f;
    float m_iouThreshold = 0.45f;
    int m_morphOpen = 5;
    int m_morphClose = 7;
    int m_morphIterations = 2;

    // 当前工作状态
    cv::Mat m_currentImage;
    cv::Mat m_currentMask;
    cv::Mat m_outlinedResult;
    cv::Mat m_bgRemovedResult;
};
```

### 14.2 初始化全流程（15 分钟）

```cpp
bool App::initialize(const string& modelPath) {
    // 第 1 层：创建界面
    m_window = make_unique<MainWindow>();
    m_window->initialize("人物自动勾选系统", 1280, 800);

    // 第 2 层：注册回调（连接 GUI 按钮和业务逻辑）
    m_window->setImportCallback( [this]{ return onImportImage(); } );
    m_window->setDetectCallback(  [this]{ onDetect(); } );
    m_window->setExportCallback(  [this]{ onExport(); } );
    m_window->setCalibrateCallback([this]{ onCalibrate(); } );
    m_window->setFeedbackCallback([this]{ onFeedback(); } );

    // 第 3 层：加载 AI 模型
    m_yoloEngine = make_unique<YoloDetector::Engine>();
    if (!m_yoloEngine->loadModel(modelPath, errorMsg)) {
        m_window->addLogError("模型加载失败: " + errorMsg);
        // 不阻止程序启动，允许浏览界面
    }

    // 第 4 层：连接校准器和推理引擎
    m_calibrator->setInferFunction(
        [this](Mat img, float conf, float iou) {
            auto dets = m_yoloEngine->detect(img, conf, iou);
            return m_yoloEngine->generateMask(img.size(), dets);
        }
    );

    // 第 5 层：加载上次校准结果
    auto cr = Calibrator::loadFromJson("training_data/calibration.json");
    m_confThreshold = cr.bestConfThreshold;
    // ...

    // 第 6 层：创建输出目录
    ExportManager::ensureOutputDir(m_baseDir);
}
```

### 14.3 完整的 onDetect 流程（30 分钟）

这是整个项目最核心的函数，汇集了前面学过的所有模块：

```cpp
void App::onDetect() {
    // ===== 前置检查 =====
    if (m_currentImage.empty()) { 显示错误; return; }
    if (!m_yoloEngine->isLoaded()) { 显示错误; return; }

    m_window->addLogInfo("开始检测人物...");
    m_window->setProcessingProgress(0.0f);

    // ===== 第 1 步：YOLO 推理 =====          ← 第 3-4 天学的
    float conf = m_window->getSensitivity();   // GUI 滑块值
    float iou = m_iouThreshold;                // 校准值
    auto detections = m_yoloEngine->detect(m_currentImage, conf, iou);
    int personCount = detections.size();

    if (personCount == 0) { 提示未检测到; return; }

    // ===== 第 2 步：生成 Mask =====           ← 第 4 天学的
    cv::Mat rawMask;
    if (m_yoloEngine->getModelInfo().hasMask) {
        rawMask = m_yoloEngine->generateMask(m_currentImage.size(), detections);
    } else {
        rawMask = 用矩形框填充;  // fallback
    }
    m_window->setProcessingProgress(0.5f);

    // ===== 第 3 步：后处理 =====              ← 第 5 天学的
    Segmentor::Parameters segParams;
    segParams.morphOpenKernel = m_morphOpen;
    segParams.morphCloseKernel = m_morphClose;
    segParams.morphIterations = m_morphIterations;
    cv::Mat refinedMask = Segmentor::process(rawMask, segParams);
    m_currentMask = refinedMask;
    m_window->setProcessingProgress(0.7f);

    // ===== 第 4 步：生成轮廓图 =====          ← 第 6 天学的
    if (m_window->isOutliningEnabled()) {
        cv::Mat withOverlay = ImageUtils::createMaskOverlay(
            m_currentImage, refinedMask, 0.25, Scalar(0,255,0));
        Outliner::Parameters outlineParams;
        outlineParams.thickness = m_window->getOutlineThickness();
        auto contours = Outliner::extractContours(refinedMask, outlineParams);
        Outliner::drawContours(withOverlay, contours.contours, ...);
        m_outlinedResult = withOverlay;
        m_window->setOutlinedImage(m_outlinedResult);
    }

    // ===== 第 5 步：生成去背图 =====          ← 第 7 天学的
    if (m_window->isBackgroundRemovalEnabled()) {
        BackgroundRemover::Parameters bgParams;
        bgParams.featherPixels = 1;
        m_bgRemovedResult = BackgroundRemover::remove(
            m_currentImage, refinedMask, bgParams);
        m_window->setBackgroundRemovedImage(m_bgRemovedResult);
    }

    // ===== 收尾 =====
    m_window->setPersonCount(personCount);
    m_window->setProcessingProgress(-1.0f);
    m_window->addLogSuccess("检测完成！检测到 " +
                            to_string(personCount) + " 个人物");
}
```

### 14.4 事件驱动的程序模型（15 分钟）

```
程序启动
  ↓
App::initialize() — 创建所有模块、注册回调、加载模型
  ↓
App::run() → m_window->run()
  ↓
主循环：每帧渲染 GUI，等待用户操作
  ↓
  ├─ 用户点击 [导入图片] → onImportImage() → 加载图片 → 更新 GUI
  ├─ 用户点击 [开始检测] → onDetect() → 完整管道 → 更新 GUI
  ├─ 用户点击 [导出结果] → onExport() → 保存文件 → 弹窗提示
  ├─ 用户点击 [开始校准] → onCalibrate() → 网格搜索 → 保存参数
  └─ 用户点击 [意见反馈] → onFeedback() → 打开反馈窗口
                              ↓
                         onFeedbackSave() → 存素材库
  ↓
用户关闭窗口 → 循环退出 → 程序结束
```

### 14.5 动手验证（15 分钟）

打开 `src/App.cpp`，找一个你最感兴趣的回调函数（比如 `onDetect`），从第一行读到最后一行的 `}`，确保你能说出每一步分别调了哪个模块的哪个函数、各模块之间数据是怎么传递的。

---

## 第 15 天：项目全局视角 — 改代码、移植、扩展

**目标**：对本项目形成完整的掌控能力——想改哪里知道去哪个文件、想移植知道怎么做、想扩展知道从哪入手。

### 15.1 快速定位指南（10 分钟）

| 我想…… | 去哪个文件 | 改什么 |
|---------|-----------|--------|
| 改默认检测灵敏度 | `App.cpp` 第 ~30 行 | `m_confThreshold = 0.5f` |
| 改轮廓颜色 | `Outliner.h` | `Parameters::color` |
| 改轮廓线宽默认值 | `Outliner.h` | `Parameters::thickness` |
| 改输出文件夹名 | `ExportManager.cpp` | `"勾选人物导出"` 字符串 |
| 改 JPG 导出质量 | `ExportManager.cpp` | `{IMWRITE_JPEG_QUALITY, 95}` |
| 加一个新按钮 | `MainWindow.cpp` | `renderControlPanel()` |
| 改 UI 文字 | `MainWindow.cpp` | 搜索 `u8"` 找到对应的字符串 |
| 改校准搜索范围 | `Calibrator.cpp` | `calibrate()` 开头的数组 |
| 改后处理参数默认值 | `Segmentor.h` | `Parameters` 结构体 |
| 改日志最大条数 | `MainWindow.h` | `MAX_LOG_ENTRIES` |
| 改窗口默认大小 | `App.cpp` | `initialize("..." , 1280, 800)` |

### 15.2 代码量统计和关键函数（10 分钟）

| 模块 | 代码量 | 最值得看懂的 3 个函数 |
|------|--------|---------------------|
| YoloDetector | ~350 行 | `loadModel()`, `detect()`, `postprocess()` |
| MainWindow | ~450 行 | `render()`, `renderControlPanel()`, `renderImagePanel()` |
| App | ~280 行 | `initialize()`, `onDetect()`, `onCalibrate()` |
| Segmentor | ~120 行 | `process()`, `fillMaskHoles()` |
| Outliner | ~80 行 | `extractContours()` |
| Calibrator | ~130 行 | `calibrate()`, `computeIoU()` |

**读代码的建议顺序**（由浅入深）：
1. `ImageUtils.cpp` — 最简单，纯工具函数
2. `Outliner.cpp` — 逻辑清晰，三个函数
3. `Segmentor.cpp` — 有图像处理概念但流程清晰
4. `Calibrator.cpp` — 理解怎么评估"好不好"
5. `YoloDetector.cpp` — 最复杂，但核心是三步：预处理→推理→后处理
6. `App.cpp` — 协调者，调用所有其他模块

### 15.3 移植到另一台电脑（20 分钟）

**方案：复制 + vcpkg 安装**

```powershell
# 目标机器上：

# 1. 安装 vcpkg（和第一天一样）
git clone https://github.com/Microsoft/vcpkg.git C:\vcpkg
cd C:\vcpkg && .\bootstrap-vcpkg.bat
setx VCPKG_ROOT "C:\vcpkg"

# 2. 安装依赖
cd C:\vcpkg
.\vcpkg install opencv[core,imgproc,dnn,imgcodecs,jpeg,png]:x64-windows
.\vcpkg install glfw3 imgui[opengl3-binding,glfw-binding] nlohmann-json:x64-windows

# 3. 复制整个 PersonOutliner 文件夹到目标机器

# 4. 编译
cd PersonOutliner
cmake --preset default -B build
cmake --build build --config Release

# 5. 复制模型文件到 models/ 目录

# 6. 运行
.\build\Release\PersonOutliner.exe
```

**移植时要带走的东西**：
- 整个 `PersonOutliner/` 文件夹（代码 + 素材库 + 校准参数）
- 模型文件 `models/*.onnx`（约 13MB，可以重新下载）

**不需要带走的**：
- `build/` 目录（重新编译会生成）
- `vcpkg_installed/` 目录（目标机器重新安装）

### 15.4 可能的功能扩展（15 分钟）

学完整个项目后，下面这些扩展可以自己做：

| 扩展 | 难度 | 需要改的文件 |
|------|------|------------|
| 支持视频/摄像头实时检测 | ★★★ | 新建 `VideoSource` 模块 + 改 App |
| 添加"撤销上一次检测"按钮 | ★ | `MainWindow.cpp` + `App.cpp` |
| 批量处理多张图片 | ★★ | `MainWindow.cpp` + `App.cpp` |
| 支持 GPU 加速（CUDA） | ★★★★ | `YoloDetector.cpp`（改 backend） |
| 导出为带透明通道的 PNG | ★ | `BackgroundRemover.cpp` |
| 记录每次检测的日志到文件 | ★ | `App.cpp` → `onDetect()` |
| 添加模型自动下载功能 | ★★ | 新建 + `App::initialize()` |

### 15.5 总结：一张图理解全部（10 分钟）

```
                         App（总控）
                           │
          ┌────────────────┼────────────────┐
          ▼                ▼                ▼
     ┌─────────┐     ┌──────────┐     ┌──────────┐
     │  GUI    │     │  Core    │     │ Training │
     │ (ImGui) │     │ Pipeline │     │  System  │
     └────┬────┘     └────┬─────┘     └────┬─────┘
          │               │               │
     MainWindow      YoloDetector     DataManager
     FeedbackDialog  Segmentor        Calibrator
                     Outliner
                     BackgroundR.
                     ImageUtils
                          │
                     ┌────┴────┐
                     ▼         ▼
              ExportManager   反馈到素材库
                     │
                     ▼
              勾选人物导出/
```

**记住这个管道就行了**：

```
图片 → YOLO检测(bbox+mask) → Segmentor后处理 → Outliner画线 → 导出JPG
                                              → BackgroundRemover去背 → 导出JPG
```

---

## 附录：每日检查清单

- [ ] 第 1 天：项目能编译运行，在界面上走通"导入→检测→导出"
- [ ] 第 2 天：会用 `cv::imread`/`cv::imwrite` 读写图片，理解 `cv::Mat` 结构
- [ ] 第 3 天：理解 YOLO 推理三步骤（预处理→forward→后处理），能调节 confThreshold
- [ ] 第 4 天：理解 prototype × coefficient 的 mask 生成原理
- [ ] 第 5 天：理解开/闭运算，能调 morphOpenKernel 和 morphCloseKernel
- [ ] 第 6 天：理解 `findContours` + `drawContours`，能改轮廓颜色和线宽
- [ ] 第 7 天：理解 `copyTo(mask)` 背景去除原理，能改背景颜色
- [ ] 第 8 天：理解 ImGui 即时模式和回调机制，能加新按钮
- [ ] 第 9 天：理解 OpenGL 纹理和视图切换，知道 Ctrl 对比怎么实现
- [ ] 第 10 天：理解导出命名规则，知道怎么改输出路径和质量
- [ ] 第 11 天：能制作参考图片对，理解文件匹配规则
- [ ] 第 12 天：理解 IoU 和网格搜索，能手动触发校准
- [ ] 第 13 天：理解反馈窗口的画笔逻辑和"闭环"设计
- [ ] 第 14 天：能从 `App::onDetect()` 第一行跟踪到最后一行
- [ ] 第 15 天：能在不改出 bug 的情况下修改现有功能或添加简单新功能
