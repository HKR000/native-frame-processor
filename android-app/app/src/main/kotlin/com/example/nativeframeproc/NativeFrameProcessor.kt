package com.example.nativeframeproc

import android.graphics.Bitmap

object NativeFrameProcessor {
    init {
        System.loadLibrary("nativeframeproc")
    }

    const val MODE_ORIGINAL = 0
    const val MODE_GRAYSCALE = 1
    const val MODE_SOBEL = 2

    external fun nativeProcessBitmap(
        src: Bitmap,
        dst: Bitmap,
        mode: Int,
        numThreads: Int,
    ): Double

    external fun nativeTriggerCrash(magicCode: Int)
}
