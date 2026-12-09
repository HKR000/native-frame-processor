# Native Frame Processor (Android NDK/JNI + Linux C++ / GDB)

A compact, device-level systems project demonstrating:
- **Android NDK / JNI**: Kotlin + Jetpack Compose app calling a shared C++17 library (`frameproc`) to run BT.601 grayscale conversion and 3×3 Sobel edge detection on RGBA8888 frames.
- **Multi-threading (`std::thread`)**: Row-band parallel frame processing configurable between `1` and `N` worker threads.
- **ADB Device Workflow**: Installing, launching modes via `adb shell`, inspecting `dumpsys meminfo`, reading `logcat`, and capturing a native `SIGSEGV` crash tombstone.
- **Linux / WSL C++ & `gdb`**: Standalone CMake target (`frame_cli`) for host benchmarking and `gdb` debugging of the deliberate `SIGSEGV` crash.

See [ARCHITECTURE.md](./ARCHITECTURE.md) for the component diagram and design notes.

---

## Repository Layout

```text
native-frame-processor/
├── native-core/                  # Shared C++17 frame processor + Linux CLI
│   ├── CMakeLists.txt
│   ├── include/frame_processor.hpp
│   └── src/
│       ├── frame_processor.cpp   # Grayscale, Sobel, std::thread pool, crash trigger
│       └── main_linux.cpp        # Linux/WSL CLI (--threads, --ppm, --crash)
├── android-app/                  # Android Gradle project (Kotlin + Compose + NDK)
│   └── app/src/main/
│       ├── cpp/
│       │   ├── CMakeLists.txt
│       │   └── jni_bridge.cpp    # jnigraphics Bitmap lock + __android_log_print
│       └── kotlin/com/example/nativeframeproc/
│           ├── NativeFrameProcessor.kt
│           ├── MainActivity.kt
│           └── ui/main/MainScreen.kt
├── captures/                     # Captured emulator outputs
│   ├── adb-logcat.txt
│   └── adb-crash-log.txt
├── ARCHITECTURE.md
└── README.md
```

---

## 1. Build & Run on Android Emulator (NDK + ADB)

### Prerequisites
- Android SDK with **NDK `28.2.13676358`** and **CMake `3.31.6`**
- An Android Virtual Device (tested on `Small_Phone`, Android 15 / API 35 `x86_64`)

### Build the Debug APK
```powershell
cd android-app
.\gradlew.bat assembleDebug
```

### Drive with ADB
```powershell
# 1. Install on running emulator
adb install -r app\build\outputs\apk\debug\app-debug.apk

# 2. Clear logs, launch Sobel mode, and inspect logcat
adb logcat -c
adb shell am start -W -n com.example.nativeframeproc/.MainActivity --es action sobel
adb logcat -d -s NativeFrameProc

# 3. Inspect process memory
adb shell dumpsys meminfo com.example.nativeframeproc

# 4. Trigger the deliberate native SIGSEGV and capture the tombstone
adb logcat -c
adb shell am start -n com.example.nativeframeproc/.MainActivity --es action crash
adb logcat -d -b main -b crash
```

### Captured Emulator Output (`captures/`)
- **Logcat (`captures/adb-logcat.txt`)**:
  ```text
  12-09 10:04:26.887  2867  2867 I NativeFrameProc: Sobel 640x480 using 4 thread(s) in 121.84 ms
  ```
- **Crash Tombstone (`captures/adb-crash-log.txt`)**:
  ```text
  12-09 10:04:53.434  3217  3217 F libc    : Fatal signal 11 (SIGSEGV), code 1 (SEGV_MAPERR), fault addr 0x0 in tid 3217 (nativeframeproc), pid 3217 (nativeframeproc)
  ...
  Cause: null pointer dereference
  backtrace:
        #00 pc 000000000002ae28  .../base.apk!libnativeframeproc.so (offset 0xbd0000)
        #01 pc 000000000002adf9  .../base.apk!libnativeframeproc.so (frameproc::trigger_deliberate_crash(int)+25)
        #02 pc 000000000002a657  .../base.apk!libnativeframeproc.so (Java_com_example_nativeframeproc_NativeFrameProcessor_nativeTriggerCrash+55)
  ```

---

## 2. Build & Debug on Ubuntu / WSL (`g++`, `cmake`, `gdb`)

```bash
cd native-core
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j

# Run 1-thread vs 4-thread benchmark & verification (writes out_gray.ppm / out_sobel.ppm with --ppm)
./build/frame_cli --threads 4 --ppm

# Debug the deliberate SIGSEGV in gdb
gdb ./build/frame_cli
(gdb) run --crash
(gdb) bt
(gdb) frame 0
(gdb) info locals
```
