#include "chip8.h"
#include "platform.h"
#include <iostream>
#include <string>
#include <chrono>
#include <thread>
#include <cstdlib>

using Clock = std::chrono::steady_clock;
constexpr auto FRAME_INTERVAL = std::chrono::microseconds(16667); //60hz, timers tick and the screen is presented once per frame
constexpr int DEFAULT_IPF = 12; //instructions per frame, 12 * 60 = 720hz which matches the old ~700hz speed
constexpr int MAX_IPF = 1000000;

void print_usage(const char* program) {
    std::cerr << "Usage: " << program << " ROM_PATH [--ipf N]\n"
              << "  --ipf N   instructions executed per 60hz frame (default " << DEFAULT_IPF << ", max " << MAX_IPF << ")\n";
}

int main(int argc, char * argv[]) {
    std::string filepath;
    int ipf = DEFAULT_IPF;

    for(int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if((arg == "--ipf" || arg == "-i") && i + 1 < argc) {
            char* end = nullptr;
            long value = std::strtol(argv[++i], &end, 10);
            if(*end != '\0' || value < 1 || value > MAX_IPF) {
                std::cerr << "Invalid --ipf value: " << argv[i] << "\n";
                return 1;
            }
            ipf = static_cast<int>(value);
        } else if(arg == "--help" || arg == "-h") {
            print_usage(argv[0]);
            return 0;
        } else if(filepath.empty()) {
            filepath = arg;
        } else {
            print_usage(argv[0]);
            return 1;
        }
    }

    if(filepath.empty()) {
        print_usage(argv[0]);
        return 1;
    }

    Chip8 chip8; //allocate chip8 class on stack 
    Platform platform;
    if(!platform.init(filepath, 800, 400, SCREEN_WIDTH, SCREEN_HEIGHT)) {
        return 1;
    }
    
    //load rom into memory
    if(!chip8.load_rom(filepath)) {
        return 1;
    }

    auto last_time = Clock::now();
    std::chrono::microseconds frame_acc{0};

    bool running = true;

    while(running) {
        running = platform.process_input(chip8.get_keypad());
        if (!running) break;

        auto now = Clock::now();
        auto dt = std::chrono::duration_cast<std::chrono::microseconds>(now - last_time);
        last_time = now;

        if(dt > std::chrono::milliseconds(250)) {
            dt = std::chrono::milliseconds(250);
        }
        frame_acc += dt;

        //each 60hz frame runs a fixed batch of instructions, then ticks the timers,
        //so programs that sync on the delay timer see a consistent instruction budget per frame
        while(frame_acc >= FRAME_INTERVAL) {
            for(int i = 0; i < ipf; i++) {
                chip8.cycle();
            }
            chip8.tick_timers();
            frame_acc -= FRAME_INTERVAL;
        }

        if(chip8.should_draw()) { //only present when the display changed since the last frame
            auto& display = chip8.get_display(); //load contents of display into buffer
            
            platform.present(display.data());
            chip8.reset_draw_flag();
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    platform.shutdown();
}