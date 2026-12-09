#include <android/bitmap.h>
#include <android/log.h>
#include <jni.h>

#include <cstring>

#include "frame_processor.hpp"

#define LOG_TAG "NativeFrameProc"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

extern "C" {

JNIEXPORT jdouble JNICALL
Java_com_example_nativeframeproc_NativeFrameProcessor_nativeProcessBitmap(
    JNIEnv* env,
    jclass /* clazz */,
    jobject src_bitmap,
    jobject dst_bitmap,
    jint mode,
    jint num_threads) {
    AndroidBitmapInfo src_info{};
    AndroidBitmapInfo dst_info{};

    if (AndroidBitmap_getInfo(env, src_bitmap, &src_info) < 0 ||
        AndroidBitmap_getInfo(env, dst_bitmap, &dst_info) < 0) {
        LOGE("AndroidBitmap_getInfo failed");
        return -1.0;
    }

    if (src_info.format != ANDROID_BITMAP_FORMAT_RGBA_8888 ||
        dst_info.format != ANDROID_BITMAP_FORMAT_RGBA_8888 ||
        src_info.width != dst_info.width ||
        src_info.height != dst_info.height) {
        LOGE("Bitmap format/dimension mismatch");
        return -1.0;
    }

    void* src_pixels = nullptr;
    void* dst_pixels = nullptr;
    if (AndroidBitmap_lockPixels(env, src_bitmap, &src_pixels) < 0) {
        LOGE("Failed to lock src bitmap pixels");
        return -1.0;
    }
    if (AndroidBitmap_lockPixels(env, dst_bitmap, &dst_pixels) < 0) {
        AndroidBitmap_unlockPixels(env, src_bitmap);
        LOGE("Failed to lock dst bitmap pixels");
        return -1.0;
    }

    const int width = static_cast<int>(src_info.width);
    const int height = static_cast<int>(src_info.height);
    const auto* in_buf = static_cast<const uint8_t*>(src_pixels);
    auto* out_buf = static_cast<uint8_t*>(dst_pixels);

    frameproc::ProcessStats stats{width, height, 1, 0.0};
    if (mode == 1) {
        stats = frameproc::rgba_to_grayscale(in_buf, out_buf, width, height, num_threads);
        LOGI("Grayscale %dx%d using %d thread(s) in %.2f ms",
             width, height, stats.threads_used, stats.elapsed_ms);
    } else if (mode == 2) {
        stats = frameproc::rgba_to_sobel_edges(in_buf, out_buf, width, height, num_threads);
        LOGI("Sobel %dx%d using %d thread(s) in %.2f ms",
             width, height, stats.threads_used, stats.elapsed_ms);
    } else {
        std::memcpy(out_buf, in_buf, static_cast<size_t>(width) * height * 4);
        LOGI("Passthrough %dx%d", width, height);
    }

    AndroidBitmap_unlockPixels(env, dst_bitmap);
    AndroidBitmap_unlockPixels(env, src_bitmap);
    return stats.elapsed_ms;
}

JNIEXPORT void JNICALL
Java_com_example_nativeframeproc_NativeFrameProcessor_nativeTriggerCrash(
    JNIEnv* /* env */,
    jclass /* clazz */,
    jint magic_code) {
    LOGE("Triggering deliberate native SIGSEGV (magic=0x%x)", magic_code);
    frameproc::trigger_deliberate_crash(static_cast<int>(magic_code));
}

}  // extern "C"
