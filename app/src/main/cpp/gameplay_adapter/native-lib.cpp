#include <jni.h>
#include <android/native_window_jni.h>
#include <android/asset_manager_jni.h>
#include <android/log.h>

#include "Engine.h"

#include <memory>
#include <mutex>

#define AID_LOG_TAG "DoomEngine"
#define AID_LOGE(...) __android_log_print(ANDROID_LOG_ERROR, AID_LOG_TAG, __VA_ARGS__)

namespace {
std::mutex gEngineMutex;
std::unique_ptr<aid2d::Engine> gEngine;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_hu_aidgames_aidengine_testbed_NativeBridge_nativeStart(
        JNIEnv* env, jobject /* thiz */, jobject surface, jobject javaAssetManager, jstring customLevelJson, jstring customTextureDirectory, jstring customLevelsDirectory) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) {
        gEngine->stop();
        gEngine.reset();
    }

    AAssetManager* assetManager = AAssetManager_fromJava(env, javaAssetManager);
    if (!assetManager) { AID_LOGE("AAssetManager_fromJava failed"); return JNI_FALSE; }

    ANativeWindow* window = ANativeWindow_fromSurface(env, surface);
    if (!window) {
        AID_LOGE("ANativeWindow_fromSurface failed");
        return JNI_FALSE;
    }

    gEngine = std::make_unique<aid2d::Engine>();
    std::string customJson;
    if (customLevelJson) { const char* chars = env->GetStringUTFChars(customLevelJson, nullptr); if (chars) { customJson.assign(chars); env->ReleaseStringUTFChars(customLevelJson, chars); } }
    std::string textureDirectory;
    if (customTextureDirectory) { const char* chars = env->GetStringUTFChars(customTextureDirectory, nullptr); if (chars) { textureDirectory.assign(chars); env->ReleaseStringUTFChars(customTextureDirectory, chars); } }
    std::string levelsDirectory;
    if (customLevelsDirectory) { const char* chars = env->GetStringUTFChars(customLevelsDirectory, nullptr); if (chars) { levelsDirectory.assign(chars); env->ReleaseStringUTFChars(customLevelsDirectory, chars); } }
    const bool started = gEngine->start(window, assetManager, customJson, textureDirectory, levelsDirectory);
    ANativeWindow_release(window);
    if (!started) {
        AID_LOGE("DOOM Engine failed to initialize EGL/OpenGL ES 3.0 or asset access");
        gEngine.reset();
        return JNI_FALSE;
    }
    return JNI_TRUE;
}

extern "C" JNIEXPORT void JNICALL
Java_hu_aidgames_aidengine_testbed_NativeBridge_nativeStop(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) {
        gEngine->stop();
        gEngine.reset();
    }
}

extern "C" JNIEXPORT void JNICALL
Java_hu_aidgames_aidengine_testbed_NativeBridge_nativeTouch(
        JNIEnv*, jobject, jint pointerId, jfloat x, jfloat y, jboolean down) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->setTouch(pointerId, x, y, down == JNI_TRUE);
}

extern "C" JNIEXPORT void JNICALL
Java_hu_aidgames_aidengine_testbed_NativeBridge_nativeClearTouches(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->clearTouches();
}

extern "C" JNIEXPORT void JNICALL
Java_hu_aidgames_aidengine_testbed_NativeBridge_nativeKey(
        JNIEnv*, jobject, jint keyCode, jboolean down) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->setKey(keyCode, down == JNI_TRUE);
}

extern "C" JNIEXPORT void JNICALL
Java_hu_aidgames_aidengine_testbed_NativeBridge_nativeGamepadAxis(
        JNIEnv*, jobject, jint axis, jfloat value) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->setGamepadAxis(axis, value);
}

extern "C" JNIEXPORT void JNICALL
Java_hu_aidgames_aidengine_testbed_NativeBridge_nativeSetControlLayout(
        JNIEnv*, jobject, jfloat ml, jfloat mt, jfloat mr, jfloat mb,
        jfloat ax, jfloat ay, jfloat ar, jfloat sx, jfloat sy, jfloat sr,
        jfloat rx, jfloat ry, jfloat rr, jfloat joystickRadiusScale, jfloat joystickSensitivity) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->setControlLayout(ml,mt,mr,mb,ax,ay,ar,sx,sy,sr,rx,ry,rr,joystickRadiusScale,joystickSensitivity);
}

extern "C" JNIEXPORT void JNICALL
Java_hu_aidgames_aidengine_testbed_NativeBridge_nativeSelectWeapon(JNIEnv*, jobject, jint weaponIndex) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->selectWeapon(weaponIndex);
}

extern "C" JNIEXPORT void JNICALL
Java_hu_aidgames_aidengine_testbed_NativeBridge_nativeSetPaused(JNIEnv*, jobject, jboolean paused) {
    std::lock_guard<std::mutex> lock(gEngineMutex);
    if (gEngine) gEngine->setPaused(paused == JNI_TRUE);
}
