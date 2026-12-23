#include <jni.h>
#include <android/log.h>
#include <dlfcn.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include "imgui.h"
#include "backends/imgui_impl_opengl3.h"
#include <atomic>
#include <thread>
#include <chrono>
#include <cstring>
#include <sys/mman.h>

#define LOG_TAG "CD_PANEL"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

struct Features {
    bool master = false, aimbot = false, silentAim = false, chams = false;
    bool esp = false, speedHack = false, jumpFly = false, noRecoil = false, cdBypass = false;
    float fov = 90.0f, smooth = 5.0f;
};
static Features features;
static std::atomic<bool> imguiReady{false};

typedef EGLBoolean (*PFN_eglSwapBuffers)(EGLDisplay, EGLSurface);
static PFN_eglSwapBuffers origSwap = nullptr;

static void InitImGui() {
    if (imguiReady.load()) return;
    ImGui::CreateContext();
    ImGui::GetIO();
    ImGui_ImplOpenGL3_Init("#version 300 es");
    imguiReady.store(true);
    LOGI("ImGui initialized");
}

static void RenderPanel() {
    if (!imguiReady.load()) return;
    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();
    ImGui::SetNextWindowSize(ImVec2(340, 460), ImGuiCond_FirstUseEver);
    ImGui::Begin("CD PANEL MODS");
    ImGui::Checkbox("Master Enable", &features.master);
    ImGui::Separator();
    ImGui::Checkbox("Aimbot", &features.aimbot);
    ImGui::SliderFloat("FOV", &features.fov, 1.0f, 360.0f);
    ImGui::SliderFloat("Smooth", &features.smooth, 1.0f, 20.0f);
    ImGui::Checkbox("Silent Aim", &features.silentAim);
    ImGui::Checkbox("Chams / Glow", &features.chams);
    ImGui::Checkbox("ESP", &features.esp);
    ImGui::Checkbox("Speed Hack", &features.speedHack);
    ImGui::Checkbox("Jump / Fly", &features.jumpFly);
    ImGui::Checkbox("No Recoil", &features.noRecoil);
    ImGui::Checkbox("CD Bypass", &features.cdBypass);
    ImGui::End();
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

static EGLBoolean HookedSwap(EGLDisplay d, EGLSurface s) {
    if (!imguiReady.load() && eglGetCurrentContext() != EGL_NO_CONTEXT) {
        InitImGui();
    }
    RenderPanel();
    return origSwap ? origSwap(d, s) : EGL_TRUE;
}

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM*, void*) {
    LOGI("JNI_OnLoad");
    std::thread([]() {
        while (true) {
            void* egl = dlopen("libEGL.so", RTLD_NOW);
            if (egl) {
                PFN_eglSwapBuffers sym = (PFN_eglSwapBuffers)dlsym(egl, "eglSwapBuffers");
                if (sym) {
                    origSwap = sym;
                    uintptr_t addr = (uintptr_t)sym;
                    uint8_t patch[16] = {0x50, 0x00, 0x00, 0x58, 0x00, 0x02, 0x1F, 0xD6};
                    uintptr_t target = (uintptr_t)&HookedSwap;
                    std::memcpy(patch + 8, &target, 8);
                    uintptr_t page = addr & ~0xFFFULL;
                    mprotect((void*)page, 0x2000, PROT_READ | PROT_WRITE | PROT_EXEC);
                    std::memcpy((void*)addr, patch, 16);
                    __builtin___clear_cache((char*)addr, (char*)(addr + 16));
                    LOGI("Hook installed at %p", (void*)addr);
                    break;
                }
            }
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }).detach();
    return JNI_VERSION_1_6;
}
