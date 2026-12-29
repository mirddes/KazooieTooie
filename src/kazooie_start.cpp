#include "kazooie_start.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdio>
#include <optional>
#include <string_view>

#include "kazooie_import.hpp"
#include "kazooie_objects/game_call.hpp"
#include "kazooie_randomizer/randomizer.hpp"
#include "kazooie_scenes.hpp"
#include "librecomp/addresses.hpp"
#include "tooie_kazooie_start.h"

// Choosing an empty file opens a second list, made like the one that Tooie's
// REPLAY entry opens and in the same state of the file select. Picking a line
// goes on to where choosing the file would have gone.
extern "C" {
void func_800C6E38(uint8_t* rdram, recomp_context* ctx);
void func_800C70B0(uint8_t* rdram, recomp_context* ctx);
void func_800DAC78(uint8_t* rdram, recomp_context* ctx);
void func_80100094(uint8_t* rdram, recomp_context* ctx);
void func_80106790(uint8_t* rdram, recomp_context* ctx);
void _gcnewoption_entrypoint_40(uint8_t* rdram, recomp_context* ctx);
void _glsavegame_entrypoint_2(uint8_t* rdram, recomp_context* ctx);
void _glsavegame_entrypoint_4(uint8_t* rdram, recomp_context* ctx);
void func_80800478_chgameselect(uint8_t* rdram, recomp_context* ctx);
void func_80801658_chgameselect(uint8_t* rdram, recomp_context* ctx);
void func_808026C8_chgameselect(uint8_t* rdram, recomp_context* ctx);
void func_80802D40_chgameselect(uint8_t* rdram, recomp_context* ctx);
void func_80802DB4_chgameselect(uint8_t* rdram, recomp_context* ctx);
void func_80802E38_chgameselect(uint8_t* rdram, recomp_context* ctx);
}

namespace tooie::kazooie {
namespace {

// The file being opened from the file select (s8), or -1 when the game starts
// for another reason, such as the title screen's demo or a replayed minigame.
constexpr uint32_t kOpeningFile = 0x8012B3F0;
constexpr uint32_t kCurrentMap = 0x80132DC2;

// The file select's record.
constexpr uint32_t kFigure = 0x28;
constexpr uint32_t kTextBox = 0x2C;
constexpr uint32_t kList = 0x30;
constexpr uint32_t kChosenItem = 0x79; // << 4; the three files are first
constexpr uint32_t kFileChosenState = 2;
constexpr uint32_t kSecondListState = 7;

constexpr uint16_t kTooieSpiralMountain = 0xAF;
constexpr uint16_t kTooieHouse = 5; // entrances of it
constexpr uint16_t kTooieLairDoor = 2;
constexpr uint8_t kSpiralMountain = 0x01;
constexpr uint8_t kFirstScene = 0x85; // of the opening: kazooie_scenes.cpp
// false opens a new file straight in Spiral Mountain, without the opening.
constexpr bool kShowOpening = true;
constexpr uint8_t kLobby = 0x69;
constexpr uint8_t kHouse = 0x8C; // Banjo's, in Kazooie's Spiral Mountain
constexpr uint16_t kTooiesOpening = 0xA1; // its first scene; the last leaves the house
constexpr uint16_t kFromHouse = 0x12;    // entrances of Spiral Mountain
constexpr uint16_t kFromLair = 0x13;
constexpr uint16_t kFromMountain = 0x12; // entrance of the lobby

constexpr uint32_t kEnteredLair = 0xBD; // Kazooie's file progress flags
constexpr uint32_t kGruntyBeaten = 0xFC;
// Ours, after the last of Kazooie's: the lair has been seen, and Tooie opens when
// the player next goes into the house. Files from builds in which it opened at the
// lair don't have it, so for them it has opened.
constexpr uint32_t kOpensAtHouse = 0x127;

constexpr uint32_t kKazooieMoves = 20;
constexpr uint32_t kFirstMoveFlag = 0xED;
// What Bottles teaches in Spiral Mountain (__chSmBottles_skipIntroTutorial in
// the decompilation's src/SM/ch/smbottles.c). Tooie numbers the moves as
// Kazooie does.
constexpr uint32_t kOpeningMoves = 1 << 0x0 | 1 << 0x3 | 1 << 0x4 | 1 << 0x5 |
                                   1 << 0x7 | 1 << 0x8 | 1 << 0xA | 1 << 0xB |
                                   1 << 0xC | 1 << 0xF;

// Numbers that no table of the game's strings has.
constexpr int32_t kFirstWords = 0x60;
constexpr std::array<std::string_view, 6> kWords = {
    "KAZOOIE TOOIE LINEAR PROGRESSION",
    "KAZOOIE TOOIE OPEN KAZOOIE MOVES",
    "KAZOOIE TOOIE OPEN TOOIE MOVES",
    "TOOIE KAZOOIE BACKTRACKING",
    "TOOIE KAZOOIE RANDOMIZER",
    "WHERE DO YOU WANT TO START?",
};
// In the order of the lines, which is not that of the numbers kept with a file.
constexpr std::array<StartKind, 5> kKinds = {
    StartKind::Kazooie, StartKind::KazooieOpen, StartKind::KazooieOpenMoves,
    StartKind::Tooie, StartKind::Randomizer};
// Tooie's own pictures beside the lines: Kazooie for the starts in Kazooie and
// Banjo for Tooie.
constexpr std::array<uint32_t, 5> kFaces = {0xD, 0xD, 0xD, 0xC, 0xC};
constexpr uint32_t kTooieLine = 3;
// The game puts the lines 0x20 apart, which leaves room for four above the words at
// the bottom.
constexpr uint32_t kLineLeft = 0x41;
constexpr uint32_t kLineTop = 0x22;
constexpr uint32_t kLineHeight = 0x1A;
constexpr uint32_t kLongestWords = 40;

bool g_allowed = false;
bool g_menu_open = false;
bool g_picked = false;
// For the file being begun. The game clears a file's progress more than once on
// the way in, so this is put into it each time.
StartKind g_new_kind = StartKind::Tooie;
uint64_t g_seed = 0; // of a new randomized file

gpr address(uint32_t vram) { return static_cast<int32_t>(vram); }

using Function = void(uint8_t*, recomp_context*);
gpr call(uint8_t* rdram, const recomp_context& now, Function* function, gpr a0 = 0,
         gpr a1 = 0, gpr a2 = 0, gpr a3 = 0, gpr a4 = 0, gpr a5 = 0) {
    recomp_context ctx = now;
    ctx.r29 = ADD32(ctx.r29, -0x20);
    ctx.r4 = a0;
    ctx.r5 = a1;
    ctx.r6 = a2;
    ctx.r7 = a3;
    MEM_W(0x10, ctx.r29) = static_cast<int32_t>(a4);
    MEM_W(0x14, ctx.r29) = static_cast<int32_t>(a5);
    function(rdram, &ctx);
    return ctx.r2;
}

gpr chosen_file(uint8_t* rdram, gpr record) {
    return MEM_BU(kChosenItem, record) >> 4;
}

bool file_used(uint8_t* rdram, const recomp_context& now, gpr file) {
    return call(rdram, now, _glsavegame_entrypoint_2, file) != 0;
}

std::array<uint8_t, kSaveBlockSize> save_block(uint8_t* rdram, gpr at) {
    std::array<uint8_t, kSaveBlockSize> bytes;
    for (size_t i = 0; i < bytes.size(); i++) bytes[i] = MEM_BU(i, at);
    return bytes;
}

// The game's own places for these are gone when it needs them, so they are kept.
gpr words(uint8_t* rdram, uint32_t line) {
    static uint32_t start = 0;
    if (start == 0) {
        const auto* const at = static_cast<uint8_t*>(
            recomp::alloc(rdram, kWords.size() * kLongestWords));
        if (at == nullptr) return 0;
        start = static_cast<uint32_t>(at - rdram) + 0x80000000U;
    }
    const gpr at = address(start + line * kLongestWords);
    for (size_t i = 0; i < kLongestWords; i++) {
        MEM_B(i, at) = i < kWords[line].size() ? kWords[line][i] : 0;
    }
    return at;
}

// As func_80802E38_chgameselect does last, but closer together.
void place_lines(uint8_t* rdram, const recomp_context& now, gpr list) {
    const gpr record = call(rdram, now, func_80106790, list);
    const gpr lines = call(rdram, now, func_80100094, record, 0);
    call(rdram, now, _gcnewoption_entrypoint_40, lines, kLineLeft, kLineTop, kLineHeight,
         std::bit_cast<int32_t>(0.8F), std::bit_cast<int32_t>(1.0F));
}

struct Room {
    uint32_t map;
    uint32_t entrance;
};

// Where the file just picked opens, when not in one of Tooie's opening scenes.
std::optional<Room> g_room;

bool has_flag(const Progress& progress, uint32_t flag) {
    return (progress.flags[flag / 8] >> (flag % 8) & 1) != 0;
}

bool entered_lair(const Progress& progress) { return has_flag(progress, kEnteredLair); }

// Where Kazooie puts a player who opens a used file (src/core2/ch/gameSelect.c).
Room continue_room(uint8_t* rdram, const recomp_context& now, gpr block,
                   const Progress& progress) {
    bool learned_all = true;
    for (uint32_t move = 0; move < kKazooieMoves; move++) {
        if ((kOpeningMoves >> move & 1) == 0) continue;
        learned_all &=
            call(rdram, now, func_800DAC78, block, kFirstMoveFlag + move) != 0;
    }
    if (learned_all && entered_lair(progress)) return {tooie_map(kLobby), kFromMountain};
    return {tooie_map(kSpiralMountain), kFromHouse};
}

bool tooie_opens_early(StartKind kind) {
    return kind == StartKind::KazooieOpen || kind == StartKind::KazooieOpenMoves;
}

// Spiral Mountain is Kazooie's, with a living Bottles, until Kazooie is finished
// or, when Tooie is open from the start, until the player has been in the lair and
// then goes into Banjo's house. From then on, and in a file begun in Tooie, it is
// Tooie's.
bool on_kazooies_mountain(const Progress& progress) {
    switch (progress.start_kind()) {
    case StartKind::Kazooie: return !has_flag(progress, kGruntyBeaten);
    case StartKind::KazooieOpen:
    case StartKind::KazooieOpenMoves:
        return !entered_lair(progress) || has_flag(progress, kOpensAtHouse);
    default: return false;
    }
}

bool on_kazooies_mountain() { return on_kazooies_mountain(save().progress()); }

// Tooie's dead Bottles only explains moves, and may be left alone, so what he
// cannot give comes with his death.
void open_tooie(uint8_t* rdram, const recomp_context& now) {
    if (save().start_kind() == StartKind::KazooieOpenMoves) {
        for (uint32_t move = 0; move < kKazooieMoves; move++) {
            call(rdram, now, func_800C70B0, move, 1);
        }
    }
    std::fprintf(stderr, "[kazooie] Tooie opens, start kind %d\n",
                 static_cast<int>(save().start_kind()));
}

} // namespace

void allow_starts() { g_allowed = true; }

StartKind start_kind() { return save().start_kind(); }

bool tooie_has_opened() { return !on_kazooies_mountain(); }

} // namespace tooie::kazooie

using namespace tooie::kazooie;

extern "C" int tooie_kz_file_chosen(uint8_t* rdram, recomp_context* ctx) {
    if (!g_allowed) return 0;
    if (g_picked) {
        g_picked = false;
        return 0;
    }
    g_new_kind = StartKind::Tooie;
    const gpr file = chosen_file(rdram, ctx->r4);
    if (file >= kSaveSlots) return 0;
    if (file_used(rdram, *ctx, file)) return 0;
    g_menu_open = true;
    call(rdram, *ctx, func_80800478_chgameselect, ctx->r4, kSecondListState);
    ctx->r2 = -1;
    return 1;
}

extern "C" int tooie_kz_start_menu(uint8_t* rdram, recomp_context* ctx) {
    if (!g_menu_open) return 0;
    const recomp_context now = *ctx;
    const gpr record = ctx->r4;
    const gpr list = MEM_W(kList, record);
    // Opens on Tooie: what the file did before there was a choice.
    call(rdram, now, func_80801658_chgameselect, MEM_W(kFigure, record), 1);
    call(rdram, now, func_80802D40_chgameselect, list, kKinds.size(), 0);
    for (uint32_t i = 0; i < kKinds.size(); i++) {
        call(rdram, now, func_80802DB4_chgameselect, list, i, kFirstWords + i,
             -1, -1, kFaces[i]);
    }
    // Any of the game's string tables will do: all the words asked for are ours.
    constexpr gpr kStrings = 0x18DE;
    call(rdram, now, func_80802E38_chgameselect, list, kStrings, kTooieLine, 0);
    place_lines(rdram, now, list);
    call(rdram, now, func_808026C8_chgameselect, MEM_W(kTextBox, record),
         kFirstWords + kKinds.size());
    ctx->r2 = -1;
    return 1;
}

extern "C" int tooie_kz_start_picked(uint8_t* rdram, recomp_context* ctx) {
    if (!g_menu_open) return 0;
    const auto line = static_cast<uint32_t>(ctx->r6);
    if (line >= kKinds.size()) return 1;
    g_menu_open = false;
    g_picked = true;
    g_new_kind = kKinds[line];
    if (g_new_kind == StartKind::Randomizer) g_seed = randomizer::new_seed();
    std::fprintf(stderr, "[kazooie] new file %c starts: %s\n",
                 'A' + static_cast<int>(chosen_file(rdram, ctx->r4)),
                 kWords[line].data());
    call(rdram, *ctx, func_80800478_chgameselect, ctx->r4, kFileChosenState);
    return 1;
}

extern "C" void tooie_kz_start_cancelled(uint8_t*, recomp_context*) {
    g_menu_open = false;
}

extern "C" void tooie_kz_start_room(uint8_t* rdram, recomp_context* ctx) {
    g_room.reset();
    if (!g_allowed) return;
    const gpr file = chosen_file(rdram, ctx->r4);
    if (file >= kSaveSlots) return;
    Room room = kShowOpening ? Room{tooie_map(kFirstScene), 0}
                             : Room{tooie_map(kSpiralMountain), kFromHouse};
    if (file_used(rdram, *ctx, file)) {
        const gpr block = call(rdram, *ctx, _glsavegame_entrypoint_4, file);
        const Progress progress = progress_in(save_block(rdram, block));
        if (progress.start_kind() == StartKind::Tooie ||
            progress.start_kind() == StartKind::Randomizer) {
            return;
        }
        // Once Tooie is open its own rule holds.
        if (tooie_opens_early(progress.start_kind()) && !on_kazooies_mountain(progress)) {
            return;
        }
        room = continue_room(rdram, *ctx, block, progress);
    } else if (!kShowOpening &&
               (g_new_kind == StartKind::Tooie || g_new_kind == StartKind::Randomizer)) {
        return; // to Tooie's opening
    }
    g_room = room;
}

extern "C" void tooie_kz_open_room(uint8_t*, recomp_context* ctx) {
    if (!g_room) return;
    ctx->r4 = g_room->map;
    ctx->r5 = g_room->entrance;
    g_room.reset();
}

extern "C" void tooie_kz_file_jiggies(uint8_t* rdram, recomp_context* ctx) {
    if (!save().enabled()) return;
    const gpr block = MEM_W(0x1C, ctx->r29);
    uint32_t found = 0;
    for (const uint8_t byte : progress_in(save_block(rdram, block)).jiggies) {
        found += std::popcount(byte);
    }
    ctx->r2 = ADD32(ctx->r2, found);
}

extern "C" int tooie_kz_start_words(uint8_t* rdram, recomp_context* ctx) {
    if (!g_allowed) return 0;
    const auto line = static_cast<int32_t>(ctx->r5) - kFirstWords;
    if (line < 0 || line >= static_cast<int32_t>(kWords.size())) return 0;
    const gpr found = words(rdram, static_cast<uint32_t>(line));
    if (found == 0) return 0;
    ctx->r2 = found;
    return 1;
}

// Tooie gives every game these moves first and then loads the file, if it has
// been used, over them. So what is taken away here is only missing from a new
// file.
extern "C" void tooie_kz_starting_moves(uint8_t* rdram, recomp_context* ctx) {
    if (!g_allowed || g_new_kind == StartKind::Tooie) return;
    if (MEM_B(0, address(kOpeningFile)) < 0) return;
    save().set_start_kind(g_new_kind);
    // Without this Bottles comments on the first jump, dive and climb.
    save().set_used_moves(0);
    for (uint32_t move = 0; move < kKazooieMoves; move++) {
        call(rdram, *ctx, func_800C70B0, move, 0);
    }
    if (g_new_kind == StartKind::Randomizer) randomizer::shuffled().begin(g_seed);
}

extern "C" void tooie_kz_leave_room(uint8_t* rdram, recomp_context* ctx) {
    if (!g_allowed) return;
    const auto to = static_cast<uint32_t>(ctx->r4);
    const uint32_t from = MEM_HU(0, address(kCurrentMap));
    if (to == tooie_map(kSpiralMountain) && save().begun_in_tooie() && cutscene_map(rdram)) {
        // Kazooie's opening is over, or skipped, and Tooie's comes straight after it.
        ctx->r4 = kTooiesOpening;
        ctx->r5 = 0;
        return;
    }
    if (from == tooie_map(kSpiralMountain)) {
        if (to == tooie_map(kLobby)) {
            if (tooie_opens_early(save().start_kind()) && on_kazooies_mountain()) {
                save().set_flag(kProgressFlags + kOpensAtHouse, true);
            }
            save().set_flag(kProgressFlags + kEnteredLair, true);
        } else if (to == tooie_map(kHouse) &&
                   save().flag(kProgressFlags + kOpensAtHouse)) {
            save().set_flag(kProgressFlags + kOpensAtHouse, false);
            open_tooie(rdram, *ctx);
            ctx->r4 = kTooiesOpening;
            ctx->r5 = 0;
            return;
        }
    }
    // Every way to either Spiral Mountain leads to the one the file is on.
    const uint32_t kazooies = tooie_map(kSpiralMountain);
    const auto entrance = static_cast<uint32_t>(ctx->r5);
    if (to == kTooieSpiralMountain && on_kazooies_mountain()) {
        ctx->r4 = kazooies;
        ctx->r5 = entrance == kTooieLairDoor ? kFromLair : kFromHouse;
    } else if (to == kazooies && !on_kazooies_mountain()) {
        ctx->r4 = kTooieSpiralMountain;
        ctx->r5 = entrance == kFromLair ? kTooieLairDoor : kTooieHouse;
    }
    if (randomizer::shuffled().on()) randomizer::redirect(from, ctx->r4, ctx->r5);
}
