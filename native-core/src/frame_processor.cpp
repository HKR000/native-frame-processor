#include "frame_processor.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <thread>
#include <vector>

namespace frameproc {

namespace {

inline uint8_t luma_at(const uint8_t* rgba, int idx) {
    const int base = idx * 4;
    const int r = rgba[base];
    const int g = rgba[base + 1];
    const int b = rgba[base + 2];
    return static_cast<uint8_t>((77 * r + 150 * g + 29 * b) >> 8);
}

int resolve_thread_count(int requested, int height) {
    if (height <= 0) return 1;
    int hw = static_cast<int>(std::thread::hardware_concurrency());
    if (hw <= 0) hw = 4;
    int clamped = std::max(1, std::min(requested, hw));
    return std::min(clamped, height);
}

template <typename RowFn>
double run_parallel_rows(int height, int num_threads, RowFn&& fn) {
    const auto t0 = std::chrono::steady_clock::now();
    if (num_threads <= 1) {
        fn(0, height);
    } else {
        std::vector<std::thread> workers;
        workers.reserve(static_cast<size_t>(num_threads));
        const int chunk = height / num_threads;
        const int rem = height % num_threads;
        int row = 0;
        for (int t = 0; t < num_threads; ++t) {
            const int count = chunk + (t < rem ? 1 : 0);
            const int start = row;
            const int end = start + count;
            row = end;
            workers.emplace_back([&fn, start, end]() { fn(start, end); });
        }
        for (auto& w : workers) {
            w.join();
        }
    }
    const auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

__attribute__((noinline)) void crash_on_null_deref(int magic_code, const char* tag) {
    volatile int local_marker = magic_code ^ 0x5A5A;
    (void)tag;
    volatile int* bad_ptr = nullptr;
    // Deliberate null-pointer write to generate a clean SIGSEGV for logcat / gdb.
    *bad_ptr = local_marker;
}

}  // namespace

ProcessStats rgba_to_grayscale(
    const uint8_t* rgba_in,
    uint8_t* rgba_out,
    int width,
    int height,
    int num_threads) {
    ProcessStats stats{width, height, 1, 0.0};
    if (!rgba_in || !rgba_out || width <= 0 || height <= 0) {
        return stats;
    }

    const int threads = resolve_thread_count(num_threads, height);
    stats.threads_used = threads;

    stats.elapsed_ms = run_parallel_rows(height, threads, [&](int y_start, int y_end) {
        for (int y = y_start; y < y_end; ++y) {
            const int row_offset = y * width * 4;
            for (int x = 0; x < width; ++x) {
                const int p = row_offset + x * 4;
                const uint8_t y_val = static_cast<uint8_t>(
                    (77 * rgba_in[p] + 150 * rgba_in[p + 1] + 29 * rgba_in[p + 2]) >> 8);
                rgba_out[p] = y_val;
                rgba_out[p + 1] = y_val;
                rgba_out[p + 2] = y_val;
                rgba_out[p + 3] = rgba_in[p + 3];
            }
        }
    });

    return stats;
}

ProcessStats rgba_to_sobel_edges(
    const uint8_t* rgba_in,
    uint8_t* rgba_out,
    int width,
    int height,
    int num_threads) {
    ProcessStats stats{width, height, 1, 0.0};
    if (!rgba_in || !rgba_out || width <= 0 || height <= 0) {
        return stats;
    }

    const int threads = resolve_thread_count(num_threads, height);
    stats.threads_used = threads;

    stats.elapsed_ms = run_parallel_rows(height, threads, [&](int y_start, int y_end) {
        for (int y = y_start; y < y_end; ++y) {
            for (int x = 0; x < width; ++x) {
                const int p = (y * width + x) * 4;
                if (x == 0 || y == 0 || x == width - 1 || y == height - 1) {
                    rgba_out[p] = 0;
                    rgba_out[p + 1] = 0;
                    rgba_out[p + 2] = 0;
                    rgba_out[p + 3] = rgba_in[p + 3];
                    continue;
                }

                const int tl = luma_at(rgba_in, (y - 1) * width + (x - 1));
                const int tc = luma_at(rgba_in, (y - 1) * width + x);
                const int tr = luma_at(rgba_in, (y - 1) * width + (x + 1));
                const int ml = luma_at(rgba_in, y * width + (x - 1));
                const int mr = luma_at(rgba_in, y * width + (x + 1));
                const int bl = luma_at(rgba_in, (y + 1) * width + (x - 1));
                const int bc = luma_at(rgba_in, (y + 1) * width + x);
                const int br = luma_at(rgba_in, (y + 1) * width + (x + 1));

                const int gx = -tl + tr - 2 * ml + 2 * mr - bl + br;
                const int gy = -tl - 2 * tc - tr + bl + 2 * bc + br;
                const int mag = std::min(255, std::abs(gx) + std::abs(gy));
                const uint8_t edge = static_cast<uint8_t>(mag);

                rgba_out[p] = edge;
                rgba_out[p + 1] = edge;
                rgba_out[p + 2] = edge;
                rgba_out[p + 3] = rgba_in[p + 3];
            }
        }
    });

    return stats;
}

void trigger_deliberate_crash(int magic_code) {
    crash_on_null_deref(magic_code, "deliberate-native-crash");
    std::abort();
}

}  // namespace frameproc
