#include "scene_skip.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>

#include "funcs.h"
#include "kazooie_audio.hpp"
#include "kazooie_enemies/port/bridge.h"
#include "kazooie_import.hpp"
#include "kazooie_scenes.hpp"
#include "tooie_kazooie_forms.h"
#include "tooie_recomp.h"
#include "ultramodern/ultramodern.hpp"

namespace tooie::cutscene_skip {
bool sequence_running(uint8_t* rdram); // cutscene_skip.cpp
}
namespace tooie::kazooie {
void update_forms(uint8_t* rdram, recomp_context* ctx);
void update_enemies(uint8_t* rdram, recomp_context* ctx);
}

namespace tooie::scene_skip {
namespace {

using Clock = std::chrono::steady_clock;

// Tooie's, USA.
constexpr uint32_t kGameState = 0x80127632;  // s16: 3 in play, 4 paused
constexpr uint32_t kGameMode = 0x80127760;   // u8: 2 while the demo runs
constexpr uint32_t kRoomPending = 0x80127642;
constexpr uint32_t kCurrentMap = 0x80132DC2;
constexpr uint32_t kPlayers = 0x80135490;
constexpr uint32_t kPlayerNumber = 0x801354DF;
constexpr uint32_t kDialog = 0x801288B0;     // the conversation's record
constexpr uint32_t kDialogText = kDialog + 0x162; // s16: its number, -1 for none
constexpr uint32_t kDialogState = kDialog + 0x15C;
constexpr uint32_t kCutsceneFlag = 0x641;    // set for as long as a cutscene runs

// What the last look at the controllers left behind, for the first of them.
constexpr uint32_t kCounts = 0x800799E0;     // how long each button has been held
constexpr uint32_t kCountsOfPad = 0x80079AC0; // the same, apart from a recorded demo's
constexpr uint32_t kStates = 0x80079AF8;     // now, before, pressed, let go; the stick
constexpr uint32_t kPad = 0x80079B40;        // as read
constexpr uint32_t kPadCopy = 0x80079B58;
constexpr std::array<uint16_t, 14> kButtons = { // in the order of the counts
    0x8000, 0x4000, 0x0002, 0x0004, 0x0008, 0x0001, 0x2000,
    0x0020, 0x0010, 0x0800, 0x0400, 0x0200, 0x0100, 0x1000,
};

// The three lists that a picture is written to: commands, matrices and corners. The
// game doesn't check their ends, and other things lie behind them.
constexpr uint32_t kListEnds = 0x80127658;   // of the last picture
constexpr uint32_t kListOf = 0x8007BEDA;     // s16: which of the two it was
constexpr uint32_t kLists = 0x8007BCD0;      // two of each kind
constexpr std::array<uint32_t, 3> kListSizes = {0x76C0, 0x12C00, 0x1AE0}; // bytes

constexpr uint32_t kStepVis = 2;             // one step is a thirtieth of a second
constexpr float kStep = kStepVis / 60.0F;
constexpr int kMostSteps = 120;              // for each picture shown
constexpr auto kStepTime = std::chrono::milliseconds(24);
// A scene can go quiet between two of its parts, with the player still held.
// But that long isn't lost from a game that begins with its rules, and holds him too.
constexpr float kQuiet = 1.0F;               // seconds of the game's time
// Something that waits for the music, or for ever, is shown again after this long.
constexpr auto kLongest = std::chrono::seconds(20);
constexpr float kDarken = 0.15F;
constexpr float kLighten = 0.25F;

enum class Mode { Off, Scene, Words };

struct State {
    Mode mode = Mode::Off;
    bool stepping = false;       // inside one of the steps in between
    bool press = false;          // A, for the box of words
    float quiet = kQuiet;        // since something was on, with the player held
    float darkness = 0.0F;
    uint16_t blocked = 0;        // buttons that count again once they are let go
    uint32_t steps = 0;
    Clock::time_point begun{};
    Clock::time_point last{};
} g_state;
std::atomic<bool> g_quiet_sound{false};

// What the steps have asked of the sounds that still play.
constexpr uint32_t kSoundSlots = 0x80128B10; // {sound, reserved}
constexpr uint32_t kSoundSlotCount = 16;
constexpr int kChanges = 4;
struct Orders {
    uint32_t sound = 0;
    bool stopped = false;
    std::array<bool, kChanges> changed{};
    std::array<uint32_t, kChanges> value{};
};
std::vector<Orders> g_orders;

Orders& orders_for(uint32_t sound) {
    const auto found = std::ranges::find(g_orders, sound, &Orders::sound);
    if (found != g_orders.end()) return *found;
    Orders& made = g_orders.emplace_back();
    made.sound = sound;
    return made;
}

gpr address(uint32_t at) { return static_cast<gpr>(static_cast<int32_t>(at)); }

bool logged() {
    static const bool on = [] {
        const char* const wanted = std::getenv("BT_HOLDSKIP");
        return wanted != nullptr && std::strcmp(wanted, "log") == 0;
    }();
    return on;
}

int32_t call(uint8_t* rdram, recomp_context* ctx, recomp_func_t* function, gpr a0 = 0) {
    const recomp_context saved = *ctx;
    ctx->r4 = a0;
    function(rdram, ctx);
    const auto result = static_cast<int32_t>(ctx->r2);
    *ctx = saved;
    return result;
}

bool in_words(uint8_t* rdram) { return MEM_H(0, address(kDialogText)) != -1; }

// A question is on its way in, or waits for its answer.
bool asked(uint8_t* rdram) {
    if (kz_question_waits() != 0) return true;
    if (!in_words(rdram)) return false;
    const uint32_t state = MEM_BU(0, address(kDialogState));
    return state == 4 || state == 9 || state == 0xB;
}

gpr player(uint8_t* rdram) {
    const uint32_t number = MEM_BU(0, address(kPlayerNumber));
    return number < 8 ? MEM_W(0, address(kPlayers + number * 4)) : 0;
}

// Whether something has taken the controls away from the player.
bool held(uint8_t* rdram) {
    const gpr record = player(rdram);
    if (record == 0) return false;
    const gpr holds = MEM_W(0xF0, record);
    return holds != 0 && MEM_BU(0x80, holds) != 0;
}

bool in_scene(uint8_t* rdram, recomp_context* ctx) {
    return call(rdram, ctx, func_800DA298, kCutsceneFlag) != 0 ||
           cutscene_skip::sequence_running(rdram) ||
           (kazooie::scene_running(rdram) && held(rdram));
}

// Whether there is anything left to skip. `passed` is the game's time since the last
// time this was asked.
bool goes_on(uint8_t* rdram, recomp_context* ctx, float passed) {
    if (in_scene(rdram, ctx) || (in_words(rdram) && held(rdram))) {
        g_state.quiet = 0.0F;
        return true;
    }
    if (!held(rdram)) {
        g_state.quiet = kQuiet;
        return false;
    }
    g_state.quiet = std::min(g_state.quiet + passed, kQuiet);
    return g_state.quiet < kQuiet;
}

// Whether the last picture came near the end of one of its lists. If a scene doesn't go
// on, the things in it can become more and more, and much faster than in play.
bool crowded(uint8_t* rdram) {
    const uint32_t which = MEM_HU(0, address(kListOf)) & 1;
    for (uint32_t i = 0; i < kListSizes.size(); i++) {
        const auto start =
            static_cast<uint32_t>(MEM_W(0, address(kLists + i * 8 + which * 4)));
        const auto end = static_cast<uint32_t>(MEM_W(0, address(kListEnds + i * 4)));
        if (end <= start || end - start > kListSizes[i]) continue; // not these lists
        if (end - start > kListSizes[i] / 4 * 3) return true;
    }
    return false;
}

void block_buttons(uint8_t* rdram) {
    const uint16_t blocked = g_state.blocked;
    if (blocked == 0) return;
    for (uint32_t i = 0; i < kButtons.size(); i++) {
        if ((blocked & kButtons[i]) == 0) continue;
        MEM_W(0, address(kCounts + i * 4)) = 0;
        MEM_W(0, address(kCountsOfPad + i * 4)) = 0;
    }
    for (uint32_t at = 0; at < 8; at += 2) {
        MEM_H(0, address(kStates + at)) =
            static_cast<int16_t>(MEM_HU(0, address(kStates + at)) & ~blocked);
    }
    MEM_H(0, address(kPadCopy)) =
        static_cast<int16_t>(MEM_HU(0, address(kPadCopy)) & ~blocked);
}

void let_go_of_stick(uint8_t* rdram) {
    MEM_W(8, address(kStates)) = 0;
    MEM_W(12, address(kStates)) = 0;
    MEM_B(2, address(kPadCopy)) = 0;
    MEM_B(3, address(kPadCopy)) = 0;
}

// Passes the last of each change on, once for each picture.
void give_orders(uint8_t* rdram, recomp_context* ctx) {
    constexpr std::array<recomp_func_t*, kChanges> kFunctions = {
        func_800DC42C, func_800DC454, func_800DC48C, func_800DC4B0};
    for (const Orders& orders : g_orders) {
        if (orders.stopped) continue;
        bool plays = false;
        for (uint32_t i = 0; i < kSoundSlotCount; i++) {
            plays |= static_cast<uint32_t>(MEM_W(0, address(kSoundSlots + i * 8))) ==
                     orders.sound;
        }
        if (!plays) continue;
        for (int what = 0; what < kChanges; what++) {
            if (!orders.changed[what]) continue;
            const recomp_context saved = *ctx;
            ctx->r4 = address(orders.sound);
            ctx->r5 = address(orders.value[what]);
            kFunctions[what](rdram, ctx);
            *ctx = saved;
        }
    }
    g_orders.clear();
}

void stop(const char* why) {
    if (logged()) {
        std::fprintf(stderr, "[skip] %s after %u steps in %.2f s\n", why, g_state.steps,
                     std::chrono::duration<double>(Clock::now() - g_state.begun).count());
    }
    g_state.mode = Mode::Off;
    g_state.press = false;
    g_quiet_sound.store(false, std::memory_order_relaxed);
}

// The part of the game's own frame (func_800123F4 to func_800A7840) that isn't drawing.
// False if it was a change of rooms.
bool step(uint8_t* rdram, recomp_context* ctx) {
    // The game's count of frames stays as it is: by it the game throws out instruments
    // that are still being played.
    call(rdram, ctx, func_800D8FA0, kStepVis);
    const bool played = call(rdram, ctx, func_800A7D84) != 0;
    if (played) { // as tooie_rt64_begin_frame
        kazooie::update_audio(rdram);
        kazooie::update_forms(rdram, ctx);
        kazooie::update_enemies(rdram, ctx);
        kazooie::update_empty_scene(rdram, ctx);
    }
    call(rdram, ctx, func_800A5D1C);
    // Not func_8008160C, which frees the models that haven't been drawn for some frames:
    // these aren't frames, and the last picture may still be being drawn.
    return played;
}

void run_scene(uint8_t* rdram, recomp_context* ctx, float seconds) {
    g_state.blocked = 0xFFFF;
    block_buttons(rdram);
    let_go_of_stick(rdram);
    g_state.darkness = std::min(g_state.darkness + seconds / kDarken, 1.0F);
    if (g_state.darkness < 1.0F) return;

    if (crowded(rdram)) return stop("too much to draw");
    const Clock::time_point begun = Clock::now();
    for (int i = 0; i < kMostSteps && Clock::now() - begun < kStepTime; i++) {
        if (MEM_H(0, address(kGameState)) == 4) return stop("paused");
        if (asked(rdram)) return stop("a question");
        if (MEM_BU(0, address(kRoomPending)) == 0 && !goes_on(rdram, ctx, kStep)) {
            return stop("over");
        }
        g_state.press = !g_state.press;
        g_state.steps++;
        g_state.stepping = true;
        const bool played = step(rdram, ctx);
        g_state.stepping = false;
        // The threads of the console take turns, and the sound's has to come up in time:
        // late, it fills a list of work while the one before is still being read from it.
        ultramodern::wait_for_external_message_timed(rdram, 0);
        ultramodern::check_running_queue(rdram);
        if (!played) break;
    }
    if (Clock::now() - g_state.begun > kLongest) stop("given up");
}

// Words while the player is free to walk: only they hurry, and not the world.
void run_words(uint8_t* rdram, recomp_context* ctx) {
    for (int i = 0; i < kMostSteps; i++) {
        if (asked(rdram)) return stop("a question");
        if (!in_words(rdram)) return stop("words over");
        if (held(rdram) || MEM_H(0, address(kGameState)) != 3) return stop("held");
        g_state.press = !g_state.press;
        g_state.steps++;
        g_state.stepping = true;
        call(rdram, ctx, func_800C0438);
        g_state.stepping = false;
    }
    if (Clock::now() - g_state.begun > kLongest) stop("given up");
}

} // namespace

bool possible(uint8_t* rdram, recomp_context* ctx) {
    if (g_state.mode != Mode::Off) return false;
    const bool on = goes_on(rdram, ctx, kStep);
    if (MEM_H(0, address(kGameState)) != 3 || MEM_BU(0, address(kGameMode)) == 2 ||
        asked(rdram)) {
        return false;
    }
    return on || in_words(rdram);
}

void start(uint8_t* rdram, recomp_context* ctx) {
    const bool words = !in_scene(rdram, ctx) && in_words(rdram) && !held(rdram);
    g_state.mode = words ? Mode::Words : Mode::Scene;
    g_state.steps = 0;
    g_state.begun = Clock::now();
    if (!words) g_quiet_sound.store(true, std::memory_order_relaxed);
    if (logged()) {
        std::fprintf(stderr, "[skip] %s in map 0x%X, text 0x%X\n",
                     words ? "words" : "a scene", MEM_HU(0, address(kCurrentMap)),
                     MEM_HU(0, address(kDialogText)));
    }
}

void ignore_start() { g_state.blocked |= 0x1000; }

bool running() { return g_state.mode != Mode::Off; }
float darkness() { return g_state.darkness; }

} // namespace tooie::scene_skip

using namespace tooie::scene_skip;

bool tooie_scene_skip_stepping() { return g_state.stepping; }

bool tooie_scene_skip_holds_change(uint32_t sound, int what, uint32_t value) {
    if (!g_state.stepping || sound == 0) return false;
    Orders& orders = orders_for(sound);
    orders.changed[what] = true;
    orders.value[what] = value;
    return true;
}

bool tooie_scene_skip_holds_stop(uint32_t sound) {
    if (!g_state.stepping || sound == 0) return false;
    Orders& orders = orders_for(sound);
    return std::exchange(orders.stopped, true);
}

float tooie_scene_skip_volume() {
    static float volume = 1.0F; // only the sound's thread uses it
    const float wanted = g_quiet_sound.load(std::memory_order_relaxed) ? 0.0F : 1.0F;
    volume += std::clamp(wanted - volume, -0.25F, 0.1F);
    return volume;
}

// func_800123BC, the game's frame, after the controllers have been read.
extern "C" void tooie_kz_skip_frame(uint8_t* rdram, recomp_context* ctx) {
    const Clock::time_point now = Clock::now();
    const float seconds =
        std::min(std::chrono::duration<float>(now - g_state.last).count(), 0.1F);
    g_state.last = now;
    if (g_state.mode == Mode::Scene) {
        run_scene(rdram, ctx, seconds);
        give_orders(rdram, ctx);
    } else {
        if (g_state.mode == Mode::Words) {
            run_words(rdram, ctx);
            give_orders(rdram, ctx);
        }
        g_state.darkness = std::max(g_state.darkness - seconds / kLighten, 0.0F);
        g_state.blocked &= MEM_HU(0, address(kPad)); // what has been let go counts again
        block_buttons(rdram);
    }
}

// func_800FB968, the update of the music. It lets go of a song's memory some frames after
// it has stopped it, and the thread that plays it may not have come up since.
extern "C" int tooie_kz_skip_music(uint8_t*, recomp_context*) {
    return g_state.stepping ? 1 : 0;
}

// gczoombox's update: the buttons it has just read, for the box to finish its words and
// go on to the next.
extern "C" void tooie_kz_skip_words(uint8_t* rdram, recomp_context* ctx) {
    if (g_state.stepping) MEM_W(0x50, ctx->r29) = g_state.press ? 1 : 0;
}

// func_800FFC3C, which takes from all objects the mark that they are in the picture, for
// the drawing to give it anew. Nothing is drawn after a step, and some scenes wait for
// something to be seen: Mumbo doesn't catch the Glowbo until he is, and Banjo throws
// others until there is no more room for them.
extern "C" int tooie_kz_skip_seen(uint8_t*, recomp_context*) {
    return g_state.stepping ? 1 : 0;
}
