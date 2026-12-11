// headless.cpp
// Runs a ROM through the emulator core with no window, using the same
// frame model as main.cpp (IPF instructions, then a 60hz timer tick).
// Prints the final screen as ASCII, and can dump every Nth frame as a PGM
// image so demos can be checked or turned into GIFs without SDL.
//
// Usage: headless ROM [--frames N] [--ipf N] [--dump DIR] [--every K]

#include "../../chip8.h"
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>

static bool write_pgm(const std::string& path, const uint8_t* pixels, int scale) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if(!f) return false;
    const int w = SCREEN_WIDTH * scale, h = SCREEN_HEIGHT * scale;
    std::fprintf(f, "P5\n%d %d\n255\n", w, h);
    for(int y = 0; y < h; y++) {
        for(int x = 0; x < w; x++) {
            std::fputc(pixels[(y / scale) * SCREEN_WIDTH + (x / scale)] ? 255 : 0, f);
        }
    }
    std::fclose(f);
    return true;
}

int main(int argc, char* argv[]) {
    std::string rom, dump_dir;
    long frames = 120, ipf = 12, every = 1;

    for(int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if(arg == "--frames" && i + 1 < argc) frames = std::atol(argv[++i]);
        else if(arg == "--ipf" && i + 1 < argc) ipf = std::atol(argv[++i]);
        else if(arg == "--dump" && i + 1 < argc) dump_dir = argv[++i];
        else if(arg == "--every" && i + 1 < argc) every = std::atol(argv[++i]);
        else if(rom.empty()) rom = arg;
        else { std::cerr << "unknown argument: " << arg << "\n"; return 1; }
    }
    if(rom.empty() || frames < 1 || ipf < 1 || every < 1) {
        std::cerr << "Usage: " << argv[0] << " ROM [--frames N] [--ipf N] [--dump DIR] [--every K]\n";
        return 1;
    }

    Chip8 chip8;
    if(!chip8.load_rom(rom)) return 1;

    for(long f = 0; f < frames; f++) {
        for(long i = 0; i < ipf; i++) chip8.cycle();
        chip8.tick_timers();
        if(!dump_dir.empty() && f % every == 0) {
            char name[64];
            std::snprintf(name, sizeof name, "/frame%05ld.pgm", f);
            if(!write_pgm(dump_dir + name, chip8.get_display().data(), 4)) {
                std::cerr << "could not write frame to " << dump_dir << "\n";
                return 1;
            }
        }
    }

    const auto& display = chip8.get_display();
    std::string line(SCREEN_WIDTH + 2, '-');
    std::cout << line << "\n";
    for(int y = 0; y < SCREEN_HEIGHT; y++) {
        std::cout << '|';
        for(int x = 0; x < SCREEN_WIDTH; x++) std::cout << (display[y * SCREEN_WIDTH + x] ? '#' : ' ');
        std::cout << "|\n";
    }
    std::cout << line << "\n";
    return 0;
}
