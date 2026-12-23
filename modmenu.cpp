#include <jni.h>
#include <android/log.h>

#include <EGL/egl.h>
#include <GLES3/gl3.h>

#include "imgui.h"
#include "backends/imgui_impl_opengl3.h"

#include <atomic>
#include <thread>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <algorithm>

#define LOG_TAG "CD_PANEL_MODS"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

namespace CDPanel {

struct Features {
    bool master = false;
    bool aimbot = false;
    bool silentAim = false;
    bool chams = false;
    bool esp = false;
    bool espBox = false;
    bool espLine = false;
    bool espName = false;
    bool espDistance = false;
    bool speedHack = false;
    bool jumpFly = false;
    bool noRecoil = false;
    bool cdBypass = false;

    float fov = 90.0f;
    float smooth = 5.0f;
    float speed = 1.0f;
    float jump = 1.0f;

    float glowColor[3] = {
        0.2f, 0.6f, 1.0f
    };
};

static Features features;

static std::atomic<bool> running{true};
static std::atomic<bool> initialized{false};
static std::atomic<bool> minimized{false};
static std::atomic<bool> visible{true};

static std::mutex renderMutex;

static EGLDisplay display = EGL_NO_DISPLAY;
static EGLContext context = EGL_NO_CONTEXT;
static EGLSurface surface = EGL_NO_SURFACE;

static int screenWidth = 0;
static int screenHeight = 0;

static bool imguiInitialized = false;

static constexpr uintptr_t InitBase = 0;
static constexpr uintptr_t GObjects = 0;
static constexpr uintptr_t GNames = 0;
static constexpr uintptr_t LocalPlayer = 0;
static constexpr uintptr_t Camera = 0;
static constexpr uintptr_t Player_Health = 0;
static constexpr uintptr_t Player_Speed = 0;
static constexpr uintptr_t Player_Jump = 0;
static constexpr uintptr_t Bone_Head = 0;

// --------------------------------------------------
// Safe pointer validation utilities
// --------------------------------------------------

static bool IsValidPointer(const void* ptr) {
    return reinterpret_cast<uintptr_t>(ptr) > 0x10000;
}

template <typename T>
static bool SafeRead(const void* address, T& output) {
    if (!IsValidPointer(address)) {
        return false;
    }

    std::memcpy(&output, address, sizeof(T));
    return true;
}

template <typename T>
static bool SafeWrite(void* address, const T& value) {
    if (!IsValidPointer(address)) {
        return false;
    }

    std::memcpy(address, &value, sizeof(T));
    return true;
}

// --------------------------------------------------
// ImGui theme
// --------------------------------------------------

static void ApplyTheme() {
    ImGuiStyle& style = ImGui::GetStyle();

    style.WindowRounding = 12.0f;
    style.ChildRounding = 9.0f;
    style.FrameRounding = 8.0f;
    style.PopupRounding = 8.0f;
    style.ScrollbarRounding = 8.0f;
    style.GrabRounding = 8.0f;
    style.TabRounding = 7.0f;

    style.WindowBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;

    style.WindowPadding = ImVec2(14, 14);
    style.FramePadding = ImVec2(10, 7);
    style.ItemSpacing = ImVec2(9, 9);

    ImVec4* c = style.Colors;

    c[ImGuiCol_WindowBg] =
        ImVec4(0.90f, 0.91f, 0.93f, 0.98f);

    c[ImGuiCol_ChildBg] =
        ImVec4(0.94f, 0.95f, 0.96f, 1.0f);

    c[ImGuiCol_Border] =
        ImVec4(0.72f, 0.74f, 0.77f, 1.0f);

    c[ImGuiCol_Text] =
        ImVec4(0.12f, 0.13f, 0.15f, 1.0f);

    c[ImGuiCol_FrameBg] =
        ImVec4(0.82f, 0.84f, 0.87f, 1.0f);

    c[ImGuiCol_FrameBgHovered] =
        ImVec4(0.75f, 0.79f, 0.84f, 1.0f);

    c[ImGuiCol_FrameBgActive] =
        ImVec4(0.68f, 0.74f, 0.82f, 1.0f);

    c[ImGuiCol_CheckMark] =
        ImVec4(0.10f, 0.40f, 0.85f, 1.0f);

    c[ImGuiCol_SliderGrab] =
        ImVec4(0.15f, 0.45f, 0.85f, 1.0f);

    c[ImGuiCol_SliderGrabActive] =
        ImVec4(0.10f, 0.35f, 0.75f, 1.0f);

    c[ImGuiCol_Button] =
        ImVec4(0.78f, 0.81f, 0.85f, 1.0f);

    c[ImGuiCol_ButtonHovered] =
        ImVec4(0.68f, 0.75f, 0.84f, 1.0f);

    c[ImGuiCol_ButtonActive] =
        ImVec4(0.60f, 0.70f, 0.82f, 1.0f);

    c[ImGuiCol_Header] =
        ImVec4(0.75f, 0.80f, 0.86f, 1.0f);

    c[ImGuiCol_HeaderHovered] =
        ImVec4(0.68f, 0.76f, 0.86f, 1.0f);

    c[ImGuiCol_HeaderActive] =
        ImVec4(0.60f, 0.70f, 0.84f, 1.0f);
}

// --------------------------------------------------
// UI components
// --------------------------------------------------

static void DrawFeatureToggle(
    const char* label,
    bool* value
) {
    ImGui::Checkbox(label, value);
}

static void DrawHeader() {
    ImGui::TextColored(
        ImVec4(0.10f, 0.35f, 0.75f, 1.0f),
        "CD PANEL MODS"
    );

    ImGui::SameLine();

    float available = ImGui::GetContentRegionAvail().x;

    ImGui::SetCursorPosX(
        ImGui::GetCursorPosX() + available - 65.0f
    );

    if (ImGui::SmallButton("-")) {
        minimized.store(true);
    }

    ImGui::SameLine();

    if (ImGui::SmallButton("X")) {
        visible.store(false);
    }

    ImGui::Separator();
}

static void DrawAimSection() {
    if (ImGui::CollapsingHeader(
        "Aim Settings",
        ImGuiTreeNodeFlags_DefaultOpen
    )) {
        DrawFeatureToggle(
            "Aimbot UI",
            &features.aimbot
        );

        ImGui::SliderFloat(
            "FOV",
            &features.fov,
            1.0f,
            360.0f,
            "%.1f"
        );

        ImGui::SliderFloat(
            "Smooth",
            &features.smooth,
            1.0f,
            20.0f,
            "%.1f"
        );

        DrawFeatureToggle(
            "Silent Aim UI",
            &features.silentAim
        );
    }
}

static void DrawVisualSection() {
    if (ImGui::CollapsingHeader(
        "Visual Settings",
        ImGuiTreeNodeFlags_DefaultOpen
    )) {
        DrawFeatureToggle(
            "Chams / Glow UI",
            &features.chams
        );

        ImGui::ColorEdit3(
            "Glow Color",
            features.glowColor
        );

        DrawFeatureToggle(
            "ESP UI",
            &features.esp
        );

        ImGui::Indent();

        DrawFeatureToggle(
            "Box",
            &features.espBox
        );

        DrawFeatureToggle(
            "Line",
            &features.espLine
        );

        DrawFeatureToggle(
            "Name",
            &features.espName
        );

        DrawFeatureToggle(
            "Distance",
            &features.espDistance
        );

        ImGui::Unindent();
    }
}

static void DrawMovementSection() {
    if (ImGui::CollapsingHeader(
        "Movement Settings"
    )) {
        DrawFeatureToggle(
            "Speed UI",
            &features.speedHack
        );

        ImGui::SliderFloat(
            "Speed Value",
            &features.speed,
            1.0f,
            10.0f
        );

        DrawFeatureToggle(
            "Jump / Fly UI",
            &features.jumpFly
        );

        ImGui::SliderFloat(
            "Jump Value",
            &features.jump,
            1.0f,
            10.0f
        );
    }
}

static void DrawMiscSection() {
    if (ImGui::CollapsingHeader(
        "Miscellaneous"
    )) {
        DrawFeatureToggle(
            "No Recoil UI",
            &features.noRecoil
        );

        DrawFeatureToggle(
            "CD Bypass UI",
            &features.cdBypass
        );
    }
}

// --------------------------------------------------
// Main interface
// --------------------------------------------------

static void DrawMinimizedIcon() {
    ImGui::SetNextWindowSize(
        ImVec2(110.0f, 65.0f),
        ImGuiCond_FirstUseEver
    );

    ImGui::SetNextWindowBgAlpha(0.95f);

    if (ImGui::Begin(
        "CD##mini",
        nullptr,
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_AlwaysAutoResize
    )) {
        if (ImGui::Button(
            "CD PANEL",
            ImVec2(90.0f, 35.0f)
        )) {
            minimized.store(false);
        }
    }

    ImGui::End();
}

static void DrawMainPanel() {
    if (!visible.load()) {
        return;
    }

    if (minimized.load()) {
        DrawMinimizedIcon();
        return;
    }

    ImGui::SetNextWindowSize(
        ImVec2(370.0f, 520.0f),
        ImGuiCond_FirstUseEver
    );

    ImGui::SetNextWindowSizeConstraints(
        ImVec2(300.0f, 350.0f),
        ImVec2(600.0f, 800.0f)
    );

    ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoCollapse;

    if (ImGui::Begin(
        "CD PANEL MODS",
        nullptr,
        flags
    )) {
        DrawHeader();

        DrawFeatureToggle(
            "Master Enable",
            &features.master
        );

        ImGui::Separator();

        ImGui::BeginChild(
            "FeatureContent",
            ImVec2(0, 0),
            true
        );

        DrawAimSection();

        DrawVisualSection();

        DrawMovementSection();

        DrawMiscSection();

        ImGui::EndChild();
    }

    ImGui::End();
}

// --------------------------------------------------
// Rendering initialization
// --------------------------------------------------

static bool InitializeImGui() {
    std::lock_guard<std::mutex> lock(renderMutex);

    if (imguiInitialized) {
        return true;
    }

    if (eglGetCurrentContext() == EGL_NO_CONTEXT) {
        LOGE("No active EGL context");
        return false;
    }

    display = eglGetCurrentDisplay();
    context = eglGetCurrentContext();
    surface = eglGetCurrentSurface(EGL_DRAW);

    if (display == EGL_NO_DISPLAY ||
        context == EGL_NO_CONTEXT ||
        surface == EGL_NO_SURFACE) {
        LOGE("Invalid EGL state");
        return false;
    }

    EGLint width = 0;
    EGLint height = 0;

    eglQuerySurface(
        display,
        surface,
        EGL_WIDTH,
        &width
    );

    eglQuerySurface(
        display,
        surface,
        EGL_HEIGHT,
        &height
    );

    screenWidth = width;
    screenHeight = height;

    IMGUI_CHECKVERSION();

    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();

    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ApplyTheme();

    if (!ImGui_ImplOpenGL3_Init("#version 300 es")) {
        LOGE("OpenGL3 backend initialization failed");

        ImGui::DestroyContext();

        return false;
    }

    imguiInitialized = true;

    LOGI("ImGui ES3 initialized");

    return true;
}

// --------------------------------------------------
// Render frame
// --------------------------------------------------

static void RenderOverlay() {
    if (!running.load()) {
        return;
    }

    if (!imguiInitialized) {
        return;
    }

    std::lock_guard<std::mutex> lock(renderMutex);

    if (eglGetCurrentContext() != context) {
        return;
    }

    EGLSurface currentSurface =
        eglGetCurrentSurface(EGL_DRAW);

    if (currentSurface == EGL_NO_SURFACE) {
        return;
    }

    EGLint width = 0;
    EGLint height = 0;

    eglQuerySurface(
        display,
        currentSurface,
        EGL_WIDTH,
        &width
    );

    eglQuerySurface(
        display,
        currentSurface,
        EGL_HEIGHT,
        &height
    );

    if (width <= 0 || height <= 0) {
        return;
    }

    screenWidth = width;
    screenHeight = height;

    ImGui_ImplOpenGL3_NewFrame();

    ImGui::NewFrame();

    DrawMainPanel();

    ImGui::Render();

    glViewport(
        0,
        0,
        screenWidth,
        screenHeight
    );

    ImGui_ImplOpenGL3_RenderDrawData(
        ImGui::GetDrawData()
    );
}

// --------------------------------------------------
// Background initialization thread
// --------------------------------------------------

static void InitializationThread() {
    LOGI("Initialization thread started");

    while (running.load()) {
        if (eglGetCurrentContext() != EGL_NO_CONTEXT) {
            if (InitializeImGui()) {
                initialized.store(true);
                break;
            }
        }

        std::this_thread::sleep_for(
            std::chrono::milliseconds(500)
        );
    }

    LOGI("Initialization thread finished");
}

// --------------------------------------------------
// JNI lifecycle
// --------------------------------------------------

static JavaVM* javaVM = nullptr;

extern "C"
JNIEXPORT jint JNICALL JNI_OnLoad(
    JavaVM* vm,
    void*
) {
    javaVM = vm;

    running.store(true);
    visible.store(true);
    minimized.store(false);

    try {
        std::thread(
            InitializationThread
        ).detach();
    } catch (...) {
        LOGE("Failed to start initialization thread");
        return JNI_ERR;
    }

    LOGI("CD PANEL MODS loaded");

    return JNI_VERSION_1_6;
}

extern "C"
JNIEXPORT void JNICALL JNI_OnUnload(
    JavaVM*,
    void*
) {
    running.store(false);
    initialized.store(false);

    std::lock_guard<std::mutex> lock(renderMutex);

    if (imguiInitialized) {
        ImGui_ImplOpenGL3_Shutdown();

        ImGui::DestroyContext();

        imguiInitialized = false;
    }

    LOGI("CD PANEL MODS unloaded");
}

// --------------------------------------------------
// Explicit renderer entry point
// Call from an application-owned EGL render loop.
// --------------------------------------------------

extern "C"
JNIEXPORT void JNICALL
Java_com_cdpanel_mods_OverlayRenderer_render(
    JNIEnv*,
    jclass
) {
    RenderOverlay();
}

extern "C"
JNIEXPORT void JNICALL
Java_com_cdpanel_mods_OverlayRenderer_setVisible(
    JNIEnv*,
    jclass,
    jboolean state
) {
    visible.store(state == JNI_TRUE);
}

extern "C"
JNIEXPORT void JNICALL
Java_com_cdpanel_mods_OverlayRenderer_setMinimized(
    JNIEnv*,
    jclass,
    jboolean state
) {
    minimized.store(state == JNI_TRUE);
}

extern "C"
JNIEXPORT void JNICALL
Java_com_cdpanel_mods_OverlayRenderer_shutdown(
    JNIEnv*,
    jclass
) {
    running.store(false);
    visible.store(false);
}

} // namespace CDPanel
