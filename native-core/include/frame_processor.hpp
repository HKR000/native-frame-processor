#pragma once

#include <cstdint>

namespace frameproc {

struct ProcessStats {
    int width = 0;
    int height = 0;
    int threads_used = 1;
    double elapsed_ms = 0.0;
};

/**
 * Converts an RGBA8888 buffer to grayscale RGBA8888 using BT.601 luma weights.
 * When num_threads > 1, rows are partitioned across std::thread workers.
 */
ProcessStats rgba_to_grayscale(
    const uint8_t* rgba_in,
    uint8_t* rgba_out,
    int width,
    int height,
    int num_threads = 1);

/**
 * Computes a 3x3 Sobel edge magnitude map from an RGBA8888 buffer.
 * Output is written as an RGBA8888 grayscale edge image with alpha preserved.
 */
ProcessStats rgba_to_sobel_edges(
    const uint8_t* rgba_in,
    uint8_t* rgba_out,
    int width,
    int height,
    int num_threads = 1);

/**
 * Deliberately triggers a native SIGSEGV for ADB tombstone / gdb debugging practice.
 */
[[noreturn]] void trigger_deliberate_crash(int magic_code);

}  // namespace frameproc
