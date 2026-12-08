#include "MainWindow.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

// 需要 GL/gl3w.h 或 GL/glew.h 或 glad/glad.h
#include <GL/gl.h>  // 系统 OpenGL 头（Windows: opengl32）

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

#include <chrono>
#include <cstdio>
#include <filesystem>

// =====================================================================
// 辅助：获取当前时间戳字符串
// =====================================================================
static std::string nowString() {
    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::system_clock::to_time_t(now);
    std::tm tm;
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d", tm.tm_hour, tm.tm_min, tm.tm_sec);
    return buf;
}

// =====================================================================
// 辅助：GLFW 错误回调
// =====================================================================
static void glfwErrorCallback(int error, const char* desc) {
    std::fprintf(stderr, "[GLFW Error %d] %s\n", error, desc);
}

// =====================================================================
// MainWindow 实现
// =====================================================================

MainWindow::MainWindow() = default;

MainWindow::~MainWindow() {
    if (m_texOriginal) deleteGLTexture(m_texOriginal);
    if (m_texOutlined) deleteGLTexture(m_texOutlined);
    if (m_texBgRemoved) deleteGLTexture(m_texBgRemoved);

    if (m_window) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(m_window);
        glfwTerminate();
    }
}

bool MainWindow::initialize(const std::string& title, int width, int height) {
    m_title = title;
    m_windowWidth = width;
    m_windowHeight = height;

    // 初始化 GLFW
    glfwSetErrorCallback(glfwErrorCallback);
    if (!glfwInit()) {
        return false;
    }

    // OpenGL 3.3 + GLSL 150
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    m_window = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
    if (!m_window) {
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(m_window);
    glfwSwapInterval(1); // vsync

    // 初始化 ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr; // 不使用 ini 配置文件

    // 设置深色主题
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 6.0f;
    style.FrameRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.FramePadding = ImVec2(8, 4);
    style.ItemSpacing = ImVec2(8, 4);

    // ImGui GLFW + OpenGL 后端初始化（必须早于字体加载）
    ImGui_ImplGlfw_InitForOpenGL(m_window, true);

    // 检测实际的 GLSL 版本
    const char* glslVersion = "#version 150";
    ImGui_ImplOpenGL3_Init(glslVersion);

    // 加载中文字体
    loadChineseFont();

    addLogInfo(u8"程序启动成功。欢迎使用人物自动勾选系统！");
    addLogInfo(u8"请先导入图片，然后点击\xe2\x80\x9c开始检测\xe2\x80\x9d。");

    return true;
}

bool MainWindow::loadChineseFont() {
    ImGuiIO& io = ImGui::GetIO();

    // 尝试多个可能的字体路径
    std::vector<std::string> fontPaths = {
        "resources/fonts/NotoSansSC-Regular.ttf",
        "resources/fonts/NotoSansSC-Medium.ttf",
        "../resources/fonts/NotoSansSC-Regular.ttf",
        "C:/Windows/Fonts/msyh.ttc",           // 微软雅黑
        "C:/Windows/Fonts/simsun.ttc",          // 宋体
        "C:/Windows/Fonts/simhei.ttf",          // 黑体
    };

    std::string loadedFont;
    for (const auto& path : fontPaths) {
        if (std::filesystem::exists(path)) {
            // 字号 16px，覆盖完整 CJK 范围
            io.Fonts->AddFontFromFileTTF(
                path.c_str(), 16.0f, nullptr,
                io.Fonts->GetGlyphRangesChineseFull());
            loadedFont = path;
            break;
        }
    }

    if (loadedFont.empty()) {
        // 如果找不到中文字体，使用默认字体（中文将显示为方块）
        io.Fonts->AddFontDefault();
        return false;
    }

    return true;
}

void MainWindow::run() {
    while (!glfwWindowShouldClose(m_window)) {
        glfwPollEvents();

        // 检查 Ctrl 键状态用于临时显示原图
        m_showOriginal = ImGui::IsKeyDown(ImGuiKey_LeftCtrl) ||
                         ImGui::IsKeyDown(ImGuiKey_RightCtrl);

        render();

        glfwSwapBuffers(m_window);
    }
}

void MainWindow::close() {
    glfwSetWindowShouldClose(m_window, GLFW_TRUE);
}

void MainWindow::render() {
    // 开始 ImGui 帧
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // --- 全屏 DockSpace ---
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    ImGuiWindowFlags mainFlags =
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_MenuBar |
        ImGuiWindowFlags_NoBringToFrontOnFocus;

    ImGui::Begin(u8"##MainDockSpace", nullptr, mainFlags);
    ImGui::PopStyleVar(2);

    renderMenuBar();

    // 左右分栏
    float controlPanelWidth = 280.0f;
    float logPanelHeight = 150.0f;

    // --- 左侧：控制面板 ---
    ImGui::BeginChild(u8"##ControlPanel",
                      ImVec2(controlPanelWidth, ImGui::GetContentRegionAvail().y - logPanelHeight - 30),
                      1 /*ImGuiChildFlags_Border*/);
    renderControlPanel();
    ImGui::EndChild();

    ImGui::SameLine();

    // --- 右侧：图像显示 ---
    ImGui::BeginChild(u8"##ImagePanel",
                      ImVec2(ImGui::GetContentRegionAvail().x,
                             ImGui::GetContentRegionAvail().y - logPanelHeight - 30),
                      1 /*ImGuiChildFlags_Border*/);
    renderImagePanel();
    ImGui::EndChild();

    // --- 底部：日志面板 ---
    ImGui::BeginChild(u8"##LogPanel", ImVec2(0, logPanelHeight), 1 /*ImGuiChildFlags_Border*/);
    renderLogPanel();
    ImGui::EndChild();

    // --- 状态栏 ---
    renderStatusBar();

    ImGui::End(); // MainDockSpace

    // --- 弹出对话框 ---
    renderDialogs();

    // --- 文件选择对话框 ---
    if (m_fileDialogOpen) {
        ImGui::OpenPopup(u8"选择图片文件");
        m_fileDialogOpen = false;
    }

    // 渲染
    ImGui::Render();
    int displayW, displayH;
    glfwGetFramebufferSize(m_window, &displayW, &displayH);
    glViewport(0, 0, displayW, displayH);
    glClearColor(0.12f, 0.12f, 0.13f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

// =====================================================================
// 菜单栏
// =====================================================================
void MainWindow::renderMenuBar() {
    if (ImGui::BeginMenuBar()) {
        if (ImGui::BeginMenu(u8"文件")) {
            if (ImGui::MenuItem(u8"导入图片", "Ctrl+O")) {
                m_fileDialogOpen = true;
            }
            if (ImGui::MenuItem(u8"导出结果", "Ctrl+S")) {
                if (m_exportCallback) m_exportCallback();
            }
            ImGui::Separator();
            if (ImGui::MenuItem(u8"退出", "Alt+F4")) {
                close();
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu(u8"视图")) {
            if (ImGui::MenuItem(u8"显示原图", "Ctrl")) {
                // Ctrl 键切换
            }
            if (ImGui::MenuItem(u8"轮廓叠加图", nullptr,
                                m_viewMode == ViewMode::Outlined)) {
                m_viewMode = ViewMode::Outlined;
            }
            if (ImGui::MenuItem(u8"背景去除图", nullptr,
                                m_viewMode == ViewMode::BackgroundRemoved)) {
                m_viewMode = ViewMode::BackgroundRemoved;
            }
            if (ImGui::MenuItem(u8"左右对比图", nullptr,
                                m_viewMode == ViewMode::Comparison)) {
                m_viewMode = ViewMode::Comparison;
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu(u8"帮助")) {
            if (ImGui::MenuItem(u8"使用说明")) {
                showInfoDialog(u8"使用说明",
                    u8"1. 点击\xe2\x80\x9c导入图片\xe2\x80\x9d选择照片\n"
                    u8"2. 点击\xe2\x80\x9c开始检测\xe2\x80\x9d自动勾选人物\n"
                    u8"3. 查看结果，满意后点击\xe2\x80\x9c导出结果\xe2\x80\x9d\n"
                    u8"4. 如需改进，使用\xe2\x80\x9c意见反馈\xe2\x80\x9d功能\n\n"
                    u8"训练模式：导入素材库图片对，点击\xe2\x80\x9c开始校准\xe2\x80\x9d\n"
                    u8"以自动优化检测参数。");
            }
            if (ImGui::MenuItem(u8"关于")) {
                showInfoDialog(u8"关于",
                    u8"人物自动勾选系统 v1.0\n\n"
                    u8"基于 YOLO + OpenCV DNN\n"
                    u8"使用 Dear ImGui 构建界面\n"
                    u8"支持 JPG/PNG/BMP 格式");
            }
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();
    }
}

// =====================================================================
// 控制面板
// =====================================================================
void MainWindow::renderControlPanel() {
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), u8"≡ 控制面板");
    ImGui::Separator();

    // --- 模式切换 ---
    ImGui::Text(u8"工作模式");
    if (ImGui::RadioButton(u8"使用模式（人物勾选）", m_mode == AppMode::Inference)) {
        m_mode = AppMode::Inference;
        addLogInfo(u8"切换到使用模式");
    }
    if (ImGui::RadioButton(u8"训练模式（素材库校准）", m_mode == AppMode::Training)) {
        m_mode = AppMode::Training;
        addLogInfo(u8"切换到训练模式");
    }
    ImGui::Separator();

    if (m_mode == AppMode::Inference) {
        // === 使用模式 ===
        ImGui::Text(u8"参数调节");
        ImGui::PushItemWidth(-1);

        ImGui::Text(u8"检测灵敏度");
        if (ImGui::SliderFloat(u8"##Sensitivity", &m_sensitivity, 0.1f, 0.9f, "%.2f")) {
            // 灵敏度变化时，可在下次检测时应用
        }
        ImGui::SetItemTooltip(u8"数值越高，检测越严格（漏检多但误检少）");

        ImGui::Text(u8"轮廓线宽");
        ImGui::SliderInt(u8"##Thickness", &m_outlineThickness, 1, 10);

        ImGui::PopItemWidth();
        ImGui::Separator();

        ImGui::Text(u8"输出选项");
        ImGui::Checkbox(u8"轮廓勾选", &m_outliningEnabled);
        ImGui::Checkbox(u8"背景去除", &m_backgroundRemovalEnabled);
        ImGui::Separator();

        // 按钮区
        ImVec2 btnSize(ImGui::GetContentRegionAvail().x, 36);

        // 导入按钮
        if (ImGui::Button(u8"📁  导入图片", btnSize)) {
            m_fileDialogOpen = true;
        }

        // 开始检测
        bool hasImage = !m_originalImage.empty();
        if (!hasImage) ImGui::BeginDisabled();
        if (ImGui::Button(u8"🔍  开始检测", btnSize)) {
            if (m_detectCallback) m_detectCallback();
        }
        if (!hasImage) ImGui::EndDisabled();

        // 导出按钮
        bool hasResult = !m_outlinedImage.empty() || !m_bgRemovedImage.empty();
        if (!hasResult) ImGui::BeginDisabled();
        if (ImGui::Button(u8"💾  导出结果", btnSize)) {
            if (m_exportCallback) m_exportCallback();
        }
        if (!hasResult) ImGui::EndDisabled();

        ImGui::Separator();

        // 意见反馈按钮
        if (ImGui::Button(u8"📝  意见反馈", btnSize)) {
            if (m_feedbackCallback) m_feedbackCallback();
        }
        ImGui::SetItemTooltip(u8"独立功能：对不满意的结果进行手动修正");

    } else {
        // === 训练模式 ===
        ImGui::TextWrapped(u8"导入带有精确人物切图的照片对，程序将自动搜索最优检测参数。");

        ImGui::Separator();
        ImGui::Text(u8"素材库");
        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f),
                           u8"请将图片对放入:\ntraining_data/original/\ntraining_data/masks/");
        ImGui::Separator();

        ImVec2 btnSize(ImGui::GetContentRegionAvail().x, 36);

        if (ImGui::Button(u8"📁  导入参考图片对", btnSize)) {
            m_fileDialogOpen = true;
            addLogInfo(u8"请选择原始图片和对应的mask图片");
        }

        if (ImGui::Button(u8"⚙  开始校准", btnSize)) {
            if (m_calibrateCallback) {
                m_calibrateCallback();
            }
        }
        ImGui::SetItemTooltip(u8"在素材库上搜索最优参数组合");
    }
}

// =====================================================================
// 图像显示面板
// =====================================================================
void MainWindow::renderImagePanel() {
    cv::Mat displayImage;
    std::string label;

    // 按 Ctrl 时临时显示原图
    if (m_showOriginal && !m_originalImage.empty()) {
        displayImage = m_originalImage;
        label = u8"原图 (Ctrl 按下中)";
    } else {
        switch (m_viewMode) {
        case ViewMode::Original:
            displayImage = m_originalImage;
            label = u8"原图";
            break;
        case ViewMode::Outlined:
            displayImage = m_outlinedImage.empty() ? m_originalImage : m_outlinedImage;
            label = u8"轮廓勾选图";
            break;
        case ViewMode::BackgroundRemoved:
            displayImage = m_bgRemovedImage.empty() ? m_originalImage : m_bgRemovedImage;
            label = u8"背景去除图";
            break;
        case ViewMode::Comparison:
            // 左右对比：在渲染时处理
            label = u8"对比视图（原图 | 结果）";
            break;
        }
    }

    // 确定显示区域大小
    ImVec2 availSize = ImGui::GetContentRegionAvail();
    float imgWidth = static_cast<float>(availSize.x - 16);
    float imgHeight = static_cast<float>(availSize.y - 40);

    if (m_viewMode == ViewMode::Comparison) {
        // 左右对比模式
        float halfWidth = (imgWidth - 20) * 0.5f;
        ImGui::Text(u8"原图");
        ImGui::SameLine(halfWidth + 30);
        ImGui::Text(u8"检测结果");

        if (!m_originalImage.empty()) {
            float scale = halfWidth / m_originalImage.cols;
            float h = m_originalImage.rows * scale;
            ImGui::Image((ImTextureID)(intptr_t)m_texOriginal,
                         ImVec2(halfWidth, h));
        }

        ImGui::SameLine();

        cv::Mat resultImg = m_outlinedImage.empty() ? m_bgRemovedImage : m_outlinedImage;
        if (!resultImg.empty()) {
            float scale = halfWidth / resultImg.cols;
            float h = resultImg.rows * scale;
            ImGui::Image((ImTextureID)(intptr_t)m_texOutlined,
                         ImVec2(halfWidth, h));
        }
    } else {
        // 单图显示模式
        if (!displayImage.empty()) {
            // 缩放以适配显示区域
            float scaleW = imgWidth / displayImage.cols;
            float scaleH = imgHeight / displayImage.rows;
            float scale = std::min(scaleW, scaleH);
            ImVec2 displaySize(displayImage.cols * scale, displayImage.rows * scale);

            // 居中显示
            float offsetX = (imgWidth - displaySize.x) * 0.5f;
            float offsetY = (imgHeight - displaySize.y) * 0.5f;
            if (offsetX > 0) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offsetX);
            if (offsetY > 0) ImGui::SetCursorPosY(ImGui::GetCursorPosY() + offsetY);

            // 选择合适的纹理
            GLuint texId = 0;
            if (m_viewMode == ViewMode::Outlined && !m_outlinedImage.empty()) {
                texId = m_texOutlined;
            } else if (m_viewMode == ViewMode::BackgroundRemoved && !m_bgRemovedImage.empty()) {
                texId = m_texBgRemoved;
            } else {
                texId = m_texOriginal;
            }

            if (texId) {
                ImGui::Image((ImTextureID)(intptr_t)texId, displaySize);
                m_imageDisplaySize = displaySize;
            }
        } else {
            // 无图像时的占位提示
            float cx = ImGui::GetCursorPosX() + imgWidth * 0.5f - 100;
            float cy = ImGui::GetCursorPosY() + imgHeight * 0.5f - 40;
            ImGui::SetCursorPos(ImVec2(cx, cy));
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f),
                               u8"暂无图片\n\n请点击\xe2\x80\x9c导入图片\xe2\x80\x9d选择照片");
        }
    }

    // 底部标签
    ImGui::Separator();
    ImGui::Text("%s", label.c_str());
    if (m_personDetected) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.3f, 1.0f),
                           u8"  |  检测到 %d 个人物", m_personCount);
    }
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 60);
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f),
                       u8"Ctrl=原图");
}

// =====================================================================
// 日志面板
// =====================================================================
void MainWindow::renderLogPanel() {
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), u8"日志输出");
    ImGui::SameLine();
    if (ImGui::SmallButton(u8"清空")) {
        m_logs.clear();
    }

    ImGui::BeginChild(u8"##LogScroll", ImVec2(0, ImGui::GetContentRegionAvail().y - 5),
                      1 /*ImGuiChildFlags_Border*/);

    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(m_logs.size()));
    while (clipper.Step()) {
        for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
            const auto& entry = m_logs[i];
            ImGui::TextColored(entry.color, "[%s] ", entry.timestamp.c_str());
            ImGui::SameLine();
            ImGui::Text("%s", entry.message.c_str());
        }
    }

    // 自动滚动到底部
    if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 10.0f) {
        ImGui::SetScrollHereY(1.0f);
    }

    ImGui::EndChild();
}

// =====================================================================
// 状态栏
// =====================================================================
void MainWindow::renderStatusBar() {
    // 不使用 ImGui 的 BeginMainMenuBar，直接用固定位置的子窗口
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6, 3));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(16, 0));

    float statusHeight = 22;
    ImVec2 avail = ImGui::GetContentRegionAvail();
    ImGui::SetCursorPos(ImVec2(0, avail.y - statusHeight));

    if (ImGui::BeginChild(u8"##StatusBar", ImVec2(avail.x, statusHeight),
                          1 /*ImGuiChildFlags_Border*/)) {
        if (m_progress >= 0.0f) {
            ImGui::ProgressBar(m_progress, ImVec2(150, 0));
            ImGui::SameLine();
        }

        const char* modeText = (m_mode == AppMode::Inference)
            ? u8"使用模式" : u8"训练模式";
        ImGui::Text(u8"模式: %s", modeText);

        ImGui::SameLine();
        bool hasImg = !m_originalImage.empty();
        ImGui::TextColored(hasImg ? ImVec4(0.3f, 1.0f, 0.3f, 1.0f)
                                  : ImVec4(0.6f, 0.6f, 0.6f, 1.0f),
                           hasImg ? u8"● 已加载图片" : u8"○ 未加载");

        ImGui::SameLine(ImGui::GetWindowWidth() - 120);
        ImGui::TextColored(ImVec4(0.5f, 0.9f, 0.5f, 1.0f), u8"就绪");
    }
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
}

// =====================================================================
// 对话框
// =====================================================================
void MainWindow::renderDialogs() {
    for (auto it = m_pendingDialogs.begin(); it != m_pendingDialogs.end();) {
        ImGui::OpenPopup(it->title.c_str());
        bool open = true;
        ImGuiWindowFlags flags = ImGuiWindowFlags_AlwaysAutoResize;
        if (ImGui::BeginPopupModal(it->title.c_str(), &open, flags)) {
            ImGui::TextWrapped("%s", it->message.c_str());
            ImGui::Separator();
            if (ImGui::Button(u8"确定", ImVec2(120, 0))) {
                open = false;
            }
            ImGui::EndPopup();
        }
        if (!open) {
            it = m_pendingDialogs.erase(it);
        } else {
            ++it;
        }
    }

    // 文件选择对话框（使用系统原生对话框）
    // 这里由 Application 层处理，GUI 层仅触发回调
}

// =====================================================================
// OpenGL 纹理管理
// =====================================================================
GLuint MainWindow::createGLTexture(const cv::Mat& image) {
    if (image.empty()) return 0;

    // BGR → RGB
    cv::Mat rgb;
    cv::cvtColor(image, rgb, cv::COLOR_BGR2RGB);
    cv::flip(rgb, rgb, 0); // OpenGL 纹理坐标 Y 轴翻转

    GLuint texId;
    glGenTextures(1, &texId);
    glBindTexture(GL_TEXTURE_2D, texId);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, 0x812F);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 0x812F);

    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, rgb.cols, rgb.rows, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, rgb.data);

    return texId;
}

void MainWindow::updateGLTexture(GLuint texId, const cv::Mat& image) {
    if (!texId || image.empty()) return;

    cv::Mat rgb;
    cv::cvtColor(image, rgb, cv::COLOR_BGR2RGB);
    cv::flip(rgb, rgb, 0);

    glBindTexture(GL_TEXTURE_2D, texId);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, rgb.cols, rgb.rows,
                    GL_RGB, GL_UNSIGNED_BYTE, rgb.data);
}

void MainWindow::deleteGLTexture(GLuint texId) {
    if (texId) {
        glDeleteTextures(1, &texId);
    }
}

void MainWindow::updateTexture(GLuint& tex, cv::Size& texSize, const cv::Mat& image) {
    if (image.empty()) {
        if (tex) {
            deleteGLTexture(tex);
            tex = 0;
        }
        texSize = cv::Size();
        return;
    }

    if (tex && texSize == image.size()) {
        // 尺寸未变：原地更新纹理内容
        updateGLTexture(tex, image);
    } else {
        // 尺寸变化或首次创建：重建纹理（glTexSubImage2D 无法改变纹理尺寸）
        if (tex) deleteGLTexture(tex);
        tex = createGLTexture(image);
        texSize = image.size();
    }
}

// =====================================================================
// 数据设置接口
// =====================================================================
void MainWindow::setOriginalImage(const cv::Mat& image) {
    m_originalImage = image.clone();
    updateTexture(m_texOriginal, m_texOriginalSize, m_originalImage);
    m_needsTextureUpdate = false;
}

void MainWindow::setOutlinedImage(const cv::Mat& image) {
    m_outlinedImage = image.clone();
    updateTexture(m_texOutlined, m_texOutlinedSize, m_outlinedImage);
}

void MainWindow::setBackgroundRemovedImage(const cv::Mat& image) {
    m_bgRemovedImage = image.clone();
    updateTexture(m_texBgRemoved, m_texBgRemovedSize, m_bgRemovedImage);
}

void MainWindow::setMask(const cv::Mat& mask) {
    m_mask = mask.clone();
}

// =====================================================================
// 状态获取
// =====================================================================
AppMode MainWindow::getMode() const { return m_mode; }
ViewMode MainWindow::getViewMode() const { return m_viewMode; }
bool MainWindow::isOutliningEnabled() const { return m_outliningEnabled; }
bool MainWindow::isBackgroundRemovalEnabled() const { return m_backgroundRemovalEnabled; }
float MainWindow::getSensitivity() const { return m_sensitivity; }
int MainWindow::getOutlineThickness() const { return m_outlineThickness; }
bool MainWindow::isPersonDetected() const { return m_personDetected; }
int MainWindow::getPersonCount() const { return m_personCount; }

// =====================================================================
// 回调设置
// =====================================================================
void MainWindow::setImportCallback(ImportCallback cb) { m_importCallback = std::move(cb); }
void MainWindow::setDetectCallback(DetectCallback cb) { m_detectCallback = std::move(cb); }
void MainWindow::setExportCallback(ExportCallback cb) { m_exportCallback = std::move(cb); }
void MainWindow::setCalibrateCallback(CalibrateCallback cb) { m_calibrateCallback = std::move(cb); }
void MainWindow::setFeedbackCallback(FeedbackCallback cb) { m_feedbackCallback = std::move(cb); }

// =====================================================================
// 日志
// =====================================================================
void MainWindow::addLog(const std::string& message, const ImVec4& color) {
    m_logs.push_back({nowString(), message, color});
    while (m_logs.size() > MAX_LOG_ENTRIES) {
        m_logs.erase(m_logs.begin());
    }
}

void MainWindow::addLogInfo(const std::string& message) {
    addLog(message, ImVec4(0.8f, 0.8f, 0.8f, 1.0f));
}

void MainWindow::addLogSuccess(const std::string& message) {
    addLog(message, ImVec4(0.3f, 1.0f, 0.3f, 1.0f));
}

void MainWindow::addLogError(const std::string& message) {
    addLog(message, ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
}

// =====================================================================
// 用户消息
// =====================================================================
void MainWindow::showInfoDialog(const std::string& title, const std::string& message) {
    m_pendingDialogs.push_back({title, message, false});
}

void MainWindow::showErrorDialog(const std::string& title, const std::string& message) {
    m_pendingDialogs.push_back({title, message, true});
}

void MainWindow::showSplash(const std::string& message) {
    // 立即渲染一帧，显示加载提示，避免用户看到白屏
    glfwPollEvents();
    int w, h;
    glfwGetFramebufferSize(m_window, &w, &h);
    glViewport(0, 0, w, h);
    glClearColor(0.12f, 0.12f, 0.13f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2((float)w, (float)h));
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs;
    ImGui::Begin("##Splash", nullptr, flags);
    ImGui::SetCursorPos(ImVec2(w / 2.0f - 120, h / 2.0f - 20));
    ImGui::Text("%s", message.c_str());
    ImGui::End();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    glfwSwapBuffers(m_window);
}

// =====================================================================
// 结果计数
// =====================================================================
void MainWindow::setPersonCount(int count) {
    m_personCount = count;
    m_personDetected = (count > 0);
}

void MainWindow::setProcessingProgress(float progress) {
    m_progress = progress;
}
