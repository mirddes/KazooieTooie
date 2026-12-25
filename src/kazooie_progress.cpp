#include "kazooie_progress.hpp"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "kazooie_import.hpp"
#include "ultramodern/ultramodern.hpp"

extern std::atomic_bool exited; // the runtime's: the player has quit

namespace tooie::kazooie {
namespace {

constexpr uint32_t kFirstLayout = 0x71C; // Kazooie asset id of map 0's layout

NoteTable g_notes;

// Quitting waits for each of the game's threads. If one never answers, the
// window stays, frozen, with the music playing. Saves are written long before
// this gives up. KT_QUIT_TEST=30 quits by itself after that many seconds.
void close_for_certain() {
    using namespace std::chrono_literals;
    const char* const test = std::getenv("KT_QUIT_TEST");
    if (test != nullptr) {
        std::this_thread::sleep_for(std::chrono::seconds(std::atoi(test)));
        std::fprintf(stderr, "[kazooie] quit test\n");
        ultramodern::quit();
    }
    while (!exited) std::this_thread::sleep_for(250ms);
    std::this_thread::sleep_for(4s);
    std::fprintf(stderr, "[kazooie] the game did not close by itself: closed\n");
    std::fflush(stderr);
#ifdef _WIN32
    TerminateProcess(GetCurrentProcess(), 0);
#else
    std::_Exit(0);
#endif
}

} // namespace

void start_progress(std::span<const uint8_t> kazooie_rom) {
    std::string error;
    if (g_notes.build(
            [&](uint32_t map) { return read_asset(kazooie_rom, kFirstLayout + map); },
            error)) {
        std::fprintf(stderr, "[kazooie] %u notes numbered\n", kNoteCount);
    } else {
        std::fprintf(stderr, "[kazooie] notes not numbered: %s\n", error.c_str());
    }
    save().enable([] { return ultramodern::get_save_file_path(); });
    std::thread(close_for_certain).detach();
}

void on_enter_map(uint32_t kazooie_map) {
    save().on_enter_level(level_of_map(kazooie_map));
}

const NoteTable& notes() { return g_notes; }

} // namespace tooie::kazooie
