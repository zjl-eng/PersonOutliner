# 第 2 天：图片怎么加载和显示 — ImageUtils 模块（详解版）

**功能需求**：程序的第一步是把用户选的照片读进内存，处理完后还要存回磁盘。

---

## 2.1 图片在 C++ 里是什么 — cv::Mat 详解（20 分钟）

### 2.1.1 从现实世界的照片说起

你在电脑上看到一张照片，双击打开，它是一张 JPG 文件。对 C++ 程序来说，它不能直接"看"这个文件——它需要把像素数据读进内存，变成一个数字矩阵。

OpenCV 用 `cv::Mat` 来存这个矩阵。**Mat = Matrix 的缩写**。

```
一张 1920x1080 的彩色照片 = 1080 行 x 1920 列 的像素表格：

    列 0       列 1       ...    列 1919
行 0  (B,G,R)  (B,G,R)           (B,G,R)
行 1  (B,G,R)  (B,G,R)           (B,G,R)
...
行1079 (B,G,R)  (B,G,R)          (B,G,R)
```

每个格子（像素）存了 3 个数字：蓝色分量、绿色分量、红色分量，每个分量 0-255。

```cpp
cv::Mat image(1080, 1920, CV_8UC3);
//              ↑      ↑      ↑
//          行数(rows) 列数(cols)  像素类型
```

### 2.1.2 CV_8UC3 是什么意思

OpenCV 用宏来描述像素格式，拆开看：

```
CV_8UC3 = CV_  8U  C3
          ↑     ↑   ↑
        前缀  8位无符号  3通道
              (0-255)  (B,G,R 三个分量)
```

| 常见类型 | 拆解 | 用途 |
|---------|------|------|
| `CV_8UC3` | 8-bit Unsigned, 3 Channels | 彩色照片（BGR 各 1 字节） |
| `CV_8UC1` | 8-bit Unsigned, 1 Channel | 灰度图（0=黑, 255=白） |
| `CV_32FC1` | 32-bit Float, 1 Channel | 浮点概率图（如 sigmoid 输出） |

**为什么是 BGR 而不是 RGB**：这是 90 年代 Intel 和 Microsoft 的硬件习惯遗留。记住这个坑就行——给 OpenCV 看的都用 BGR，显示到屏幕上才转 RGB。

### 2.1.3 怎么读写某个像素

```cpp
cv::Mat img = cv::imread("photo.jpg");  // img 是 CV_8UC3，存了 BGR 三通道

// 读第 y 行、第 x 列的像素（注意：先 y 后 x！不是 (x,y) 而是 (y,x)）
cv::Vec3b pixel = img.at<cv::Vec3b>(y, x);
//          ↑ Vec3b = 3 个 uchar 的向量

uchar blue  = pixel[0];  // 第 0 个分量 = B
uchar green = pixel[1];  // 第 1 个分量 = G
uchar red   = pixel[2];  // 第 2 个分量 = R

// 如果要修改这个像素为纯红色（B=0, G=0, R=255）：
img.at<cv::Vec3b>(y, x) = cv::Vec3b(0, 0, 255);

// 灰度图（CV_8UC1）用 at<uchar>：
uchar grayValue = grayImg.at<uchar>(y, x);  // 直接得到一个 0-255 的值
```

**关于 `at<cv::Vec3b>`**：`at` 是 `cv::Mat` 的成员函数，用来访问指定位置的像素。`<cv::Vec3b>` 是模板参数，告诉编译器"这个 Mat 的每个元素是 3 个 uchar"。如果是灰度图，用 `at<uchar>` 就行。

### 2.1.4 `image.empty()` 是什么

`empty()` 是 `cv::Mat` 类的一个成员函数。它返回 `bool`（true/false），表示这张图片是否"为空"——即有没有分配内存、有没有像素数据。

```cpp
cv::Mat img1 = cv::imread("exist.jpg");    // 读成功 → img1 有数据
cv::Mat img2 = cv::imread("notexist.jpg"); // 读失败 → img2 是空的

img1.empty();  // → false（有数据）
img2.empty();  // → true（没数据）
```

**为什么能作为 if 条件**：`if (image.empty())` 等价于 `if (image.empty() == true)`。当 `cv::imread` 读不到文件（路径错误、格式不支持、文件损坏等），它不抛出异常，而是返回一个空的 Mat。所以**每次读图后都必须检查 `.empty()`**。

---

## 2.2 核心函数：读图 — loadImage 逐行讲解（30 分钟）

打开 `src/core/ImageUtils.cpp`，逐行理解。下面不是示范代码——这就是项目里的真实代码，你可以直接打开文件对着看。

```cpp
cv::Mat loadImage(const std::string& path, std::string& errorMsg) {
```

函数声明。
- `path`：输入参数，文件路径字符串，比如 `"D:/photos/beach.jpg"`
- `errorMsg`：**输出参数**。它是引用类型（`&`），函数内部修改它，调用方就能看到错误信息。如果加载成功，这个变量不变。
- 返回值：`cv::Mat`，读到的图片数据。如果失败，返回一个空的 Mat。

```cpp
    if (!std::filesystem::exists(path)) {
        errorMsg = "文件不存在: " + path;
        return cv::Mat();
    }
```

**`std::filesystem::exists` 是什么**：`std::filesystem` 是 C++17 标准库里的命名空间，专门处理文件和目录相关操作。`exists(path)` 检查 `path` 这个路径对应的文件是否真实存在于磁盘上。

`!` 取反，所以 `!exists(path)` 意思是"文件不存在"。

**为什么要在 imread 之前自己检查**：如果路径是错的，`cv::imread` 只会返回一个空 Mat，不会告诉你具体原因。提前检查可以给出更清晰的中文错误提示。

**`return cv::Mat()`**：`cv::Mat()` 是无参构造函数，创建一个"空"的 Mat。调用方用 `image.empty()` 能检测到它。

```cpp
    cv::Mat image = cv::imread(path, cv::IMREAD_COLOR);
```

**`cv::imread` 做了什么**：
1. 打开 `path` 指向的磁盘文件
2. 根据文件扩展名（.jpg / .png / .bmp）自动选择对应的解码器
3. 把压缩的图片数据解压成像素矩阵
4. 返回一个 `cv::Mat`，里面是按行排列的 BGR 像素值

**`cv::IMREAD_COLOR`**：告诉 OpenCV"以彩色模式读取"。无论原图是什么格式（JPG、PNG、BMP），读到内存后都是 3 通道 BGR。

其他可能的值：
- `IMREAD_GRAYSCALE`：以灰度模式读取（单通道）
- `IMREAD_UNCHANGED`：保留原始格式（比如 PNG 的透明通道 alpha）

**支持的文件格式**：OpenCV 支持 JPG、PNG、BMP、TIFF、WebP 等。具体取决于编译 OpenCV 时开启了哪些编解码器。我们用 vcpkg 安装时指定了 `[jpeg,png]`，所以 JPG 和 PNG 一定支持。程序通过 `isSupportedFormat()` 在文件对话框里就过滤了格式——只让用户选 `.jpg/.jpeg/.png/.bmp`。

```cpp
    if (image.empty()) {
        errorMsg = "无法加载图片，请确认文件格式正确: " + path;
        return cv::Mat();
    }

    return image;
}
```

**为什么要检查 `image.empty()`**：`cv::imread` 读失败时不抛异常，只返回空 Mat。失败原因可能是：
- 文件损坏（下载不完整）
- 扩展名和实际格式不匹配（比如把 .png 改成 .jpg）
- 文件权限不足
- 内存不够

**`return image`**：读成功，把像素矩阵返回给调用方。

---

## 2.3 核心函数：写图 — saveImage 逐行讲解（15 分钟）

```cpp
bool saveImage(const std::string& path, const cv::Mat& image,
               int jpgQuality, std::string& errorMsg) {

    if (image.empty()) {
        errorMsg = "图片为空，无法保存";
        return false;
    }

    // === 第 1 步：确保目标文件夹存在 ===
    std::filesystem::path filePath(path);
    auto parentDir = filePath.parent_path();
    if (!parentDir.empty() && !std::filesystem::exists(parentDir)) {
        std::filesystem::create_directories(parentDir);
    }
```

**这段在做什么**：假设用户给的路径是 `"./勾选人物导出/photo_outlined.jpg"`。如果 `勾选人物导出` 这个文件夹还不存在，直接写文件会失败。

分解每一步：
1. `std::filesystem::path(path)` — 把字符串转成路径对象
2. `.parent_path()` — 提取文件夹部分。`"./勾选人物导出/photo_outlined.jpg"` → `"./勾选人物导出"`
3. `!exists(parentDir)` — 检查这个文件夹是否存在
4. `create_directories(parentDir)` — 不存在就创建。**注意是 `directories`（复数），会递归创建多层目录**，相当于命令行 `mkdir -p`

```cpp
    // === 第 2 步：根据扩展名选编码参数 ===
    std::vector<int> params;
    std::string ext = getExtension(path);  // 取扩展名，如 ".jpg"
    if (ext == ".jpg" || ext == ".jpeg") {
        params = { cv::IMWRITE_JPEG_QUALITY, jpgQuality };
        //         ↑ 参数名：告诉 OpenCV 下一项是 JPG 质量
        //                      ↑ 参数值：0=最差 100=最好
    } else if (ext == ".png") {
        params = { cv::IMWRITE_PNG_COMPRESSION, 3 };
        // PNG 用压缩级别代替质量，0=不压缩文件最大，9=压缩最多文件最小但慢
    }
    // BMP 等格式不需要参数，params 保持为空 vector
```

**`cv::IMWRITE_JPEG_QUALITY` 不是判断逻辑，它是一个常量标识符**。它的值是 OpenCV 内部定义的一个整数（比如 1），`cv::imwrite` 读到这个标识符就明白"下一个数字是 JPG 压缩质量"。这是 OpenCV 的约定——你不需要理解底层，只需要知道这对 `{标识符, 值}` 的写法。

```cpp
    // === 第 3 步：写入磁盘 ===
    return cv::imwrite(path, image, params);
}
```

**`cv::imwrite` 做了什么**：
1. 看 `path` 的扩展名（如 `.jpg`），自动选择对应的编码器（JPEG 编码器）
2. 把 `image` 这个像素矩阵压缩成 JPG 二进制数据
3. 把二进制数据写入磁盘文件——就是 `path` 指定的那个位置
4. 返回 `true`（写入成功）或 `false`（写入失败）

**写到哪里**：就写在 `path` 参数指定的完整路径。比如 `path = "./勾选人物导出/photo_outlined.jpg"`，那就写到当前工作目录下的 `勾选人物导出` 文件夹里。

**为什么函数直接 `return cv::imwrite(...)`**：`cv::imwrite` 本身返回 bool（成功/失败），我们不需要额外处理，直接把它的返回值传给调用方。调用方看到 false 就知道导出失败了，可以弹错误提示。

---

## 2.4 格式转换和缩放函数（20 分钟）

### 2.4.1 resizeToFit — 等比例缩放

```cpp
cv::Mat resizeToFit(const cv::Mat& image, int maxWidth, int maxHeight) {
    // 步骤 1：计算缩放比例
    double scaleW = (double)maxWidth / image.cols;
    double scaleH = (double)maxHeight / image.rows;
    double scale = std::min(scaleW, scaleH);  // 取更小的，保证不超出边界
```

**`image.cols` 和 `image.rows`**：
- `image.cols` = columns = 列数 = 图片的**宽度**（像素数）
- `image.rows` = rows = 行数 = 图片的**高度**（像素数）
- 一张 1920x1080 的图，`cols=1920, rows=1080`

**为什么取 `min(scaleW, scaleH)`**：举个例子：
```
原图 4000x2000，目标区域 800x800

scaleW = 800/4000 = 0.2  → 按宽度缩：4000→800, 2000→400  ← 宽高都不超 800
scaleH = 800/2000 = 0.4  → 按高度缩：4000→1600, 2000→800  ← 宽度 1600 超出了！

取 min(0.2, 0.4) = 0.2
最终尺寸 = 4000x0.2 x 2000x0.2 = 800x400  ← 两个方向都在 800 以内
```

```cpp
    // 步骤 2：执行缩放
    cv::Mat resized;
    cv::resize(image, resized, cv::Size(), scale, scale, cv::INTER_AREA);
    return resized;
}
```

**`cv::resize` 参数逐项解释**：

| 参数位置 | 值 | 含义 |
|---------|-----|------|
| 第 1 个 | `image` | 输入：要被缩放的图片 |
| 第 2 个 | `resized` | 输出：缩放后的图片（函数会往里面写数据） |
| 第 3 个 | `cv::Size()` | 目标尺寸。这里传空（默认 0x0），表示"用后面的 scale 因子计算" |
| 第 4 个 | `scale` | X 方向缩放因子。0.5 = 宽度变为原来一半 |
| 第 5 个 | `scale` | Y 方向缩放因子。同上 |
| 第 6 个 | `cv::INTER_AREA` | 插值算法。缩小图片时 `INTER_AREA` 效果最好（清晰、无锯齿） |

**缩放大小如何控制**：不是固定值。`maxWidth` 和 `maxHeight` 是调用方传入的——在 GUI 里显示时，会根据窗口当前大小动态算。比如：

```cpp
// 窗口宽 800，留给图片的区域约 600，那就：
cv::Mat displayImg = ImageUtils::resizeToFit(hugeImage, 600, 400);
```

### 2.4.2 getBasename — 提取文件名（去掉目录和扩展名）

```cpp
std::string getBasename(const std::string& path) {
    return std::filesystem::path(path).stem().string();
}
```

这三步链式调用，拆开看：

```cpp
// path = "C:/photos/vacation.jpg"

auto p = std::filesystem::path(path);  // → 路径对象（不是字符串了）
auto s = p.stem();                      // → "vacation"（去掉了 C:/photos/ 和 .jpg）
auto result = s.string();               // → std::string("vacation")
return result;
```

**`stem()` 是什么**：`stem` 英文意思是"去掉枝叶的茎"。在路径处理中，它去掉目录部分和扩展名部分，只保留纯粹的文件名。

其他例子：
```
"D:/CPP_Projects/PersonOutliner/勾选人物导出/photo_outlined_20260725.jpg"
→ .stem() → "photo_outlined_20260725"

"photo.png"
→ .stem() → "photo"
```

### 2.4.3 getExtension — 提取扩展名

```cpp
std::string getExtension(const std::string& path) {
    std::string ext = std::filesystem::path(path).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    return ext;
}
```

`.extension()` 提取扩展名（含点号），比如 `.JPG`。然后 `std::transform` + `::tolower` 把所有字符转小写 → `.jpg`。这样无论用户文件是大写 `.JPG` 还是 `.Jpg`，都能统一比较。

### 2.4.4 getTimestamp — 生成时间戳

```cpp
std::string getTimestamp() {
    auto now = std::chrono::system_clock::now();                  // 获取当前时间点
    auto time = std::chrono::system_clock::to_time_t(now);        // 转成 C 风格秒数
    std::tm tm;
    localtime_s(&tm, &time);   // 转成 {年,月,日,时,分,秒} 结构体
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%04d%02d%02d_%02d%02d%02d",
        tm.tm_year + 1900,    // tm_year 是从 1900 开始算的，所以要加 1900
        tm.tm_mon + 1,        // tm_mon 是 0-11，所以要加 1
        tm.tm_mday,
        tm.tm_hour, tm.tm_min, tm.tm_sec);
    return buf;  // 比如 "20260725_143022"
}
```

这个函数在导出时生成文件名后缀，确保每次导出的文件不会重名覆盖上一次的。

---

## 2.5 代码的实际调用链（25 分钟）

### 从用户点击按钮到图片显示在屏幕上，完整追踪每一步：

---

**步骤 1：按钮点击检测**

`MainWindow::render()` 每秒被调用 60 次（60 FPS）。每一次都执行 `renderControlPanel()`：

```cpp
// 在 MainWindow.cpp 的 renderControlPanel() 中：
if (ImGui::Button("导入图片", btnSize)) {
    m_fileDialogOpen = true;  // 标记：下次渲染时弹出文件对话框
}
```

ImGui 每帧都在检查"鼠标是不是在这个按钮上、是不是点击了"。点击的那一帧，`Button()` 返回 `true`。

---

**步骤 2：文件对话框弹窗**

同一帧内，在 `render()` 的末尾：

```cpp
if (m_fileDialogOpen) {
    ImGui::OpenPopup("选择图片文件");
    m_fileDialogOpen = false;
}
```

但我们的实现实际上使用了 Windows 原生对话框（`openFileDialog`），这个调用发生在回调函数里，不是 ImGui 的弹窗。

---

**步骤 3：App::onImportImage() 被调用**

```cpp
// MainWindow 里存的回调函数被触发：
if (m_importCallback) {
    auto files = m_importCallback();  // → 调用 App::onImportImage()
}
```

这里的关键是**回调函数不属于 MainWindow，是 App 在初始化时注册进来的**：

```cpp
// App::initialize() 中：
m_window->setImportCallback([this]() { return onImportImage(); });
```

`[this]() { return onImportImage(); }` 是一个 lambda 表达式：
- `[this]` = 捕获当前 App 对象的指针，这样 lambda 内部可以调用 App 的方法
- `()` = 没有参数
- `{ return onImportImage(); }` = 执行体：调用 App::onImportImage()，把返回值传出去

---

**步骤 4：onImportImage 内部的执行顺序**

```cpp
std::vector<std::string> App::onImportImage() {
    // 4a. 打开 Windows 原生文件选择对话框
    auto files = openFileDialog("图片文件 (*.jpg;*.jpeg;*.png;*.bmp)");
    // 此时弹出一个 Windows 标准"打开文件"窗口
    // 用户可以浏览文件夹、选文件、点"打开"
    // 选中后，files[0] = "D:/photos/beach.jpg"
    
    if (files.empty()) return files;  // 用户点了取消 → 啥都不做

    // 4b. 调用 ImageUtils 加载图片
    std::string errorMsg;
    cv::Mat image = ImageUtils::loadImage(files[0], errorMsg);
    // ↓ 进入 ImageUtils::loadImage 内部
    //   ① std::filesystem::exists("D:/photos/beach.jpg") → true
    //   ② cv::imread("D:/photos/beach.jpg", IMREAD_COLOR)
    //      → OpenCV 打开文件、解码、把像素读进内存
    //      → 返回 cv::Mat (3000行 x 4000列 x 3通道BGR)
    //   ③ image.empty() → false（读成功了）
    //   ④ return image → 回到 onImportImage

    if (image.empty()) {
        // 加载失败 → 日志区显示红色错误 + 弹错误对话框
        m_window->addLogError(errorMsg);
        m_window->showErrorDialog("导入失败", errorMsg);
        return files;
    }

    // 4c. 保存图片到 App 的成员变量
    m_currentImagePath = files[0];     // 记住路径（导出时用来生成文件名）
    m_currentImage = image;            // 记住原图（检测时要用）

    // 4d. 清空上一次的检测结果
    m_outlinedResult.release();        // release() = 释放 Mat 占用的内存
    m_bgRemovedResult.release();
    m_currentMask.release();

    // 4e. 把图片传给 GUI 层
    m_window->setOriginalImage(image);
    // ↓ 进入 MainWindow::setOriginalImage
    //   ① m_originalImage = image.clone();  // 深拷贝（不共享内存）
    //   ② cv::cvtColor(image, rgb, BGR2RGB);  // BGR→RGB
    //   ③ cv::flip(rgb, rgb, 0);  // 上下翻转（OpenGL Y轴向上，图片Y轴向下）
    //   ④ glTexImage2D(GL_TEXTURE_2D, ..., RGB, ..., rgb.data);
    //      → 把 RGB 像素上传到 GPU 显存
    //   ⑤ 纹理 ID 存到 m_texOriginal

    // 4f. 更新 GUI 状态
    m_window->setPersonCount(0);       // 还没检测，人数清零
    m_window->setProcessingProgress(-1.0f);  // 隐藏进度条

    // 4g. 写日志
    m_window->addLogSuccess(
        "图片加载成功: " + ImageUtils::getBasename(files[0]) +
        " (" + std::to_string(image.cols) + "x" + std::to_string(image.rows) + ")"
    );
    // → 日志区显示绿色文字："[14:30:22] 图片加载成功: beach (4000x3000)"

    return files;
}
```

---

**步骤 5：图片显示（发生在下一帧）**

`onImportImage` 执行完了，但用户还没看到图片——因为当前帧的 `renderImagePanel()` 已经跑过了（它在 `renderControlPanel` 之前执行，那时候图片还没加载进来）。

下一帧（1/60 秒后），`render()` 再次被调用 → `renderImagePanel()` 执行：

```cpp
void MainWindow::renderImagePanel() {
    // 选择用哪个纹理
    GLuint texId = m_texOriginal;  // 有图片了，不是 0 了！

    // 如果当前视图模式是"轮廓叠加"，且已经有处理结果：
    if (m_viewMode == ViewMode::Outlined && !m_outlinedImage.empty()) {
        texId = m_texOutlined;  // 用轮廓图的纹理
    }

    // 计算缩放比例
    float scaleW = availableWidth / m_originalImage.cols;   // 如 600/4000=0.15
    float scaleH = availableHeight / m_originalImage.rows;  // 如 400/3000=0.13
    float scale = std::min(scaleW, scaleH);  // 0.13

    // 显示纹理
    ImGui::Image(
        (ImTextureID)(intptr_t)texId,
        ImVec2(m_originalImage.cols * scale, m_originalImage.rows * scale)
    );
    // → 图片出现在屏幕右侧
}
```

---

**为什么需要"下一帧"而不是立刻显示**：这是 ImGui 即时模式的特性。UI 不是"先创建控件再修改属性"，而是"每帧重新画"。图片数据要在渲染函数跑到 `renderImagePanel` 时才能被画出来——而这个函数在 `renderControlPanel`（触发回调的地方）之前就已经执行过了。所以必须等下一帧。

---

## 2.6 动手验证（10 分钟）

在项目目录下，用 Developer Command Prompt 编译运行：

```cmd
cd D:\CPP_Projects\Cherno_Course\PersonOutliner
cmake --build build --config Release
cd build\Release
PersonOutliner.exe
```

操作步骤：
1. 点击"导入图片" → 选一张 JPG 照片
2. 观察日志区显示"图片加载成功"和尺寸
3. 观察图像区显示原图
4. 按 Ctrl 键 → 此时应该还是原图（因为还没做检测，没有轮廓图可以对比）

如果程序启动就崩（昨天的遗留问题），今天我们来排查：确认 `models/yolov8n-seg.onnx` 文件存在且大小正确（约 13.8 MB）。
