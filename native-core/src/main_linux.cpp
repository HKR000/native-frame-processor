#include "frame_processor.hpp"

#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

std::vector<uint8_t> make_synthetic_frame(int width, int height) {
    std::vector<uint8_t> buf(static_cast<size_t>(width) * height * 4);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const int idx = (y * width + x) * 4;
            const bool checker = ((x / 32) + (y / 32)) % 2 == 0;
            buf[idx] = static_cast<uint8_t>(checker ? 220 : 40);
            buf[idx + 1] = static_cast<uint8_t>((x * 255) / width);
            buf[idx + 2] = static_cast<uint8_t>((y * 255) / height);
            buf[idx + 3] = 255;
        }
    }
    return buf;
}

void write_ppm(const std::string& path, const uint8_t* rgba, int width, int height) {
    std::ofstream out(path, std::ios::binary);
    out << "P6\n" << width << " " << height << "\n255\n";
    for (int i = 0; i < width * height; ++i) {
        const uint8_t rgb[3] = {rgba[i * 4], rgba[i * 4 + 1], rgba[i * 4 + 2]};
        out.write(reinterpret_cast<const char*>(rgb), 3);
    }
}

}  // namespace

int main(int argc, char** argv) {
    bool do_crash = false;
    bool save_ppm = false;
    int threads = 4;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--crash") {
            do_crash = true;
        } else if (arg == "--ppm") {
            save_ppm = true;
        } else if (arg == "--threads" && i + 1 < argc) {
            threads = std::stoi(argv[++i]);
        }
    }

    if (do_crash) {
        std::cout << "[frame_cli] Triggering deliberate SIGSEGV for gdb inspection...\n";
        frameproc::trigger_deliberate_crash(0x1337);
    }

    constexpr int kWidth = 1280;
    constexpr int kHeight = 720;
    const auto input = make_synthetic_frame(kWidth, kHeight);
    std::vector<uint8_t> gray_1t(input.size());
    std::vector<uint8_t> gray_mt(input.size());
    std::vector<uint8_t> sobel_1t(input.size());
    std::vector<uint8_t> sobel_mt(input.size());

    const auto g1 = frameproc::rgba_to_grayscale(input.data(), gray_1t.data(), kWidth, kHeight, 1);
    const auto gm = frameproc::rgba_to_grayscale(input.data(), gray_mt.data(), kWidth, kHeight, threads);

    const auto s1 = frameproc::rgba_to_sobel_edges(input.data(), sobel_1t.data(), kWidth, kHeight, 1);
    const auto sm = frameproc::rgba_to_sobel_edges(input.data(), sobel_mt.data(), kWidth, kHeight, threads);

    const bool gray_match = (std::memcmp(gray_1t.data(), gray_mt.data(), input.size()) == 0);
    const bool sobel_match = (std::memcmp(sobel_1t.data(), sobel_mt.data(), input.size()) == 0);

    std::cout << "Resolution: " << kWidth << "x" << kHeight << "\n";
    std::cout << "Grayscale (1 thread):  " << g1.elapsed_ms << " ms\n";
    std::cout << "Grayscale (" << gm.threads_used << " threads): " << gm.elapsed_ms
              << " ms | exact match=" << (gray_match ? "YES" : "NO") << "\n";
    std::cout << "Sobel     (1 thread):  " << s1.elapsed_ms << " ms\n";
    std::cout << "Sobel     (" << sm.threads_used << " threads): " << sm.elapsed_ms
              << " ms | exact match=" << (sobel_match ? "YES" : "NO") << "\n";

    if (save_ppm) {
        write_ppm("out_gray.ppm", gray_mt.data(), kWidth, kHeight);
        write_ppm("out_sobel.ppm", sobel_mt.data(), kWidth, kHeight);
        std::cout << "Wrote out_gray.ppm and out_sobel.ppm\n";
    }

    return (gray_match && sobel_match) ? 0 : 1;
}
