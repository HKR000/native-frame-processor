# Architecture Note: Native Frame Processor

## Overview
`native-frame-processor` is a cross-platform C++17 image-processing module (`native-core`) shared between:
1. An **Android application** (`android-app`) using **JNI + Android NDK + CMake**.
2. A **standalone Linux/WSL CLI** (`frame_cli`) for host benchmarking and `gdb` native crash debugging.

```text
+-------------------------------------------------------+
| Android App (Kotlin + Jetpack Compose)                |
|   MainActivity / FrameProcessorScreen                 |
|     -> NativeFrameProcessor.nativeProcessBitmap(...)  |
+--------------------------+----------------------------+
                           | JNI (jnigraphics)
                           v
+-------------------------------------------------------+
| JNI Bridge (android-app/app/src/main/cpp/jni_bridge)  |
|   - Locks AndroidBitmap RGBA_8888 pixels in-place     |
|   - Logs timing & thread count via __android_log_print|
+--------------------------+----------------------------+
                           |
                           v
+-------------------------------------------------------+
| Shared C++17 Core (native-core/)                      |
|   - rgba_to_grayscale()   (BT.601 luma)               |
|   - rgba_to_sobel_edges() (3x3 Sobel Gx/Gy magnitude) |
|   - run_parallel_rows()   (std::thread row-band split)|
|   - trigger_deliberate_crash() (SIGSEGV null deref)   |
+--------------------------^----------------------------+
                           |
+--------------------------+----------------------------+
| Linux / WSL CLI (native-core/src/main_linux.cpp)      |
|   - 1-thread vs N-thread correctness & timing check   |
|   - --ppm output & --crash flag for gdb backtraces    |
+-------------------------------------------------------+
```

## Key Design Choices

1. **Zero-Copy Bitmap Access via `jnigraphics`**:
   - Instead of marshalling `IntArray` or `ByteArray` across the JNI boundary, `jni_bridge.cpp` calls `AndroidBitmap_lockPixels` on both source and destination `ARGB_8888` bitmaps, passes raw `uint8_t*` pointers directly to `frameproc`, and unlocks them immediately after processing.
2. **Row-Band Parallelism with `std::thread`**:
   - `run_parallel_rows()` partitions `[0, height)` into contiguous row bands across `num_threads` workers (clamped to `std::thread::hardware_concurrency()`).
   - Because each output pixel in both grayscale and 3×3 Sobel depends only on read-only input pixels and writes to disjoint destination rows, no mutexes or atomics are required during the hot loop.
3. **Deterministic Native Crash Diagnostics**:
   - `trigger_deliberate_crash(int magic_code)` calls a `noinline` helper `crash_on_null_deref()` that writes to a `nullptr` after computing `local_marker = magic_code ^ 0x5A5A`.
   - On Android, `debuggerd` / `libc` emits a `SIGSEGV` (`SEGV_MAPERR`, `fault addr 0x0`) tombstone in `logcat` with symbolicated frames (`trigger_deliberate_crash`, `nativeTriggerCrash`).
   - On Linux/WSL, compiling with `-g` allows `gdb` to inspect the exact faulting line, `local_marker`, and full call stack.
