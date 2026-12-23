#include <jni.h>
#include <android/log.h>
#include <atomic>
#include <thread>
#include <chrono>

#define LOG_TAG "CD_PANEL"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

static std::atomic<bool> modEnabled{false};

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM*, void*) {
    LOGI("CD_PANEL loaded - safe mode");
    return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT void JNICALL
Java_com_maskgun_mod_ModBridge_setEnabled(JNIEnv*, jclass, jboolean v) {
    modEnabled.store(v == JNI_TRUE);
    LOGI("Mod enabled: %d", modEnabled.load());
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_maskgun_mod_ModBridge_isEnabled(JNIEnv*, jclass) {
    return modEnabled.load() ? JNI_TRUE : JNI_FALSE;
}
