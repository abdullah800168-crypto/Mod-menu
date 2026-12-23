#include <jni.h>
#include <android/log.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include "imgui.h"
#include "backends/imgui_impl_opengl3.h"
#include <atomic>

struct Features {
    bool master = false;
    bool aimbot = false;
    bool silentAim = false;
    bool chams = false;
    bool esp = false;
    bool speedHack = false;
    bool jumpFly = false;
    bool noRecoil = false;
    bool cdBypass = false;
    float fov = 90.0f;
    float smooth = 5.0f;
};
static Features features;

static bool imguiInit = false;

static void InitImGui() {
    if (imguiInit) return;
    ImGui::CreateContext();
    ImGui::GetIO();
    ImGui_ImplOpenGL3_Init("#version 300 es");
    imguiInit = true;
}

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM*, void*) {
    __android_log_print(ANDROID_LOG_INFO, "CD_PANEL", "LOADED");
    return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT void JNICALL
Java_com_cdpanel_mods_OverlayRenderer_render(JNIEnv*, jclass) {
    InitImGui();
    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();

    ImGui::Begin("CD PANEL MODS");
    ImGui::Checkbox("Master Enable", &features.master);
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
