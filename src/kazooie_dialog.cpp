#include "kazooie_dialog.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <map>
#include <set>
#include <unordered_map>
#include <utility>

#include "kazooie_actors.hpp"
#include "kazooie_import.hpp"
#include "kazooie_models.hpp"
#include "kazooie_save.hpp"
#include "kazooie_scenes.hpp"
#include "kazooie_start.hpp"
#include "kazooie_text.hpp"
#include "librecomp/addresses.hpp"
#include "tooie_kazooie_dialog.h"

// Tooie's dialogue code is Kazooie's, a little further on. It is asked to show
// text number kTextBase + n, and the hooks at the bottom answer when it wants
// the words of such a text or a portrait numbered from kPortraitBase.
namespace tooie::kazooie {
namespace {

constexpr uint32_t kTextBase = 0x5000; // Tooie keeps text numbers in 16 bits
constexpr uint32_t kFirstText = 0xA0B;
constexpr uint32_t kLastText = 0x11C9;

constexpr uint32_t kShow = 0x800C0534;
constexpr uint32_t kIsShowing = 0x800C0638;
constexpr uint32_t kShowing = 0x800C064C;
constexpr uint32_t kCloseText = 0x800C067C;
constexpr uint32_t kActorOfMarker = 0x80106790;
constexpr uint32_t kLoadedText = 0x80127600;       // where its words are
constexpr uint32_t kLoadedTextNumber = 0x80127604; // -1 for none

gpr address(uint32_t at) { return static_cast<gpr>(static_cast<int32_t>(at)); }

std::unordered_map<uint32_t, std::vector<uint8_t>> g_texts;
constexpr size_t kLongestOwnText = 512;
size_t g_longest = kLongestOwnText;
std::array<uint16_t, kPortraitCount> g_pictures{}; // Tooie assets, 0 for none
std::array<std::vector<Voice>, kPortraitCount> g_voices;

// The portraits that menu_portrait was asked for, from kMenuPortraits up.
constexpr uint32_t kMenuPortraits = 0xF0; // Tooie's own end long before
constexpr size_t kMostMenuPortraits = 0x100 - kMenuPortraits;
std::vector<uint32_t> g_menu_portraits;

constexpr uint32_t kBottles = 0xF;         // Kazooie's portrait
constexpr uint32_t kGhostOfBottles = 0x9E; // Tooie's
std::set<uint32_t> g_ghost_texts; // the ones that his ghost was last asked to say
bool g_ghost_talks = false;       // in the text loaded last
constexpr uint32_t kTooieFlag = 0x800DA298; // (flag)
constexpr uint32_t kBottlesRevived = 0x3B;

bool has_picture(uint32_t index) { return g_pictures[index] != 0; }

struct Waiting {
    uint32_t marker;
    Conversation talk;
};
std::vector<Waiting> g_waiting;
constexpr size_t kMostWaiting = 8; // Tooie queues four

// Finds the conversation a function of ours is called for, and its speaker.
Waiting* waiting_for(recomp_context* ctx) {
    const auto marker = static_cast<uint32_t>(ctx->r4);
    const uint32_t text = static_cast<uint32_t>(ctx->r5) - kTextBase;
    const auto found = std::ranges::find_if(g_waiting, [&](const Waiting& w) {
        return w.marker == marker && w.talk.text == text;
    });
    return found == g_waiting.end() ? nullptr : &*found;
}

gpr speaker_of(Game& game, uint32_t marker) {
    if (marker == 0) return 0;
    game.call(kActorOfMarker, address(marker));
    return address(static_cast<uint32_t>(game.result()));
}

// The three functions the game calls with (marker, text, value). A conversation
// is copied out first, because starting another changes the list.
void on_end(uint8_t* rdram, recomp_context* ctx) {
    Waiting* const found = waiting_for(ctx);
    if (found == nullptr) return;
    const Waiting waiting = std::move(*found);
    g_waiting.erase(g_waiting.begin() + (found - g_waiting.data()));
    if (!waiting.talk.on_end) return;
    const auto answer = static_cast<int32_t>(ctx->r6);
    Game game(rdram, ctx);
    Talk talk{game, rdram, speaker_of(game, waiting.marker), waiting.talk.text};
    waiting.talk.on_end(talk, answer);
}

void on_trigger(uint8_t* rdram, recomp_context* ctx) {
    Waiting* const found = waiting_for(ctx);
    if (found == nullptr || !found->talk.on_trigger) return;
    const Waiting waiting = *found;
    const auto number = static_cast<int32_t>(ctx->r6);
    Game game(rdram, ctx);
    Talk talk{game, rdram, speaker_of(game, waiting.marker), waiting.talk.text};
    waiting.talk.on_trigger(talk, number);
}

void on_gap(uint8_t* rdram, recomp_context* ctx) {
    int32_t answer = 0;
    Waiting* const found = waiting_for(ctx);
    if (found != nullptr && found->talk.on_gap) {
        const Waiting waiting = *found;
        const auto entry = static_cast<int32_t>(ctx->r6);
        Game game(rdram, ctx);
        Talk talk{game, rdram, speaker_of(game, waiting.marker),
                  waiting.talk.text};
        answer = waiting.talk.on_gap(talk, entry);
    }
    ctx->r2 = answer;
}

// Which message goes with which flag: src/core2/progressDialog.c in the
// Banjo-Kazooie decompilation (github.com/n64decomp/banjo-kazooie, CC0).
const std::map<uint32_t, uint32_t> kFirstTimeTexts = {
    {0x03, 0xD9C}, {0x04, 0xD9D}, {0x05, 0xD9E}, {0x06, 0xD9F}, {0x07, 0xDA0},
    {0x08, 0xB46}, {0x09, 0xA21}, {0x0A, 0xDA1}, {0x0B, 0xDA2}, {0x0C, 0xDA3},
    {0x0F, 0xC85}, {0x10, 0xA7E}, {0x14, 0xC11}, {0x86, 0xAE1}, {0x95, 0xB50},
    {0xA7, 0xF7B}, {0xA9, 0xBA0}, {0xAA, 0xCE6}, {0xAB, 0xBA1}, {0xAC, 0xBA2},
    {0xBE, 0xFA8}, {0xBF, 0xFA9}, {0xC0, 0xFAA}, {0xDD, 0xCE7},
};
const std::map<uint32_t, uint32_t> kSessionTexts = {
    {0x9E, 0xBA3},  {0x9F, 0xCE8},  {0xA0, 0x1032}, {0xA1, 0x1033},
    {0xA2, 0x1034}, {0xA3, 0x1035}, {0xA4, 0x1036}, {0xA5, 0x1037},
    {0xA6, 0x1038}, {0xA7, 0x1039}, {0xA8, 0x103A}, {0xA9, 0x103B},
    {0xAA, 0x103C}, {0xAB, 0x103D}, {0xAC, 0xA88},  {0xAD, 0xAE2},
    {0xAE, 0xC8B},  {0xAF, 0xC8C},  {0xB0, 0xFBD},  {0xC2, 0xE36},
    {0xC5, 0xDB6},  {0x0C, 0xA24},  {0x0D, 0xA25},
};

bool say_for_flag(Game& game, uint8_t* rdram, uint32_t flag, uint32_t mask,
                  const std::map<uint32_t, uint32_t>& texts, uint32_t base) {
    const auto text = texts.find(flag);
    if (text == texts.end() || save().flag(base + flag)) return false;
    Conversation talk;
    talk.text = text->second;
    talk.mask = mask;
    if (!start_conversation(game, rdram, talk)) return false;
    save().set_flag(base + flag, true);
    return true;
}

} // namespace

bool start_conversation(Game& game, uint8_t* rdram, const Conversation& talk) {
    if (!g_texts.contains(talk.text)) {
        std::fprintf(stderr, "[kazooie] no conversation 0x%X\n", talk.text);
        return false;
    }
    static const GameFunction end(on_end);
    static const GameFunction trigger(on_trigger);
    static const GameFunction gap(on_gap);
    const gpr marker =
        talk.speaker != 0 ? static_cast<gpr>(MEM_W(actor::kMarker, talk.speaker)) : 0;
    const gpr stack = game.vector() - 0x40;
    MEM_W(0x10, stack) = static_cast<int32_t>(end.address());
    MEM_W(0x14, stack) = static_cast<int32_t>(trigger.address());
    MEM_W(0x18, stack) = talk.on_gap ? static_cast<int32_t>(gap.address()) : 0;
    MEM_W(0x1C, stack) = 0;

    // Added first, in case it calls one of ours as it starts.
    const Waiting waiting{static_cast<uint32_t>(marker), talk};
    std::vector<Waiting> before = g_waiting;
    if (g_waiting.size() == kMostWaiting) g_waiting.erase(g_waiting.begin());
    g_waiting.push_back(waiting);
    const std::set<uint32_t> ghost_texts_before = g_ghost_texts;
    if (talk.ghost_of_bottles) {
        g_ghost_texts.insert(talk.text);
    } else {
        g_ghost_texts.erase(talk.text);
    }
    game.call(kShow, kTextBase + talk.text, talk.mask, talk.look_at, marker);
    if (game.result() != 0) return true;
    g_waiting = std::move(before);
    g_ghost_texts = ghost_texts_before;
    return false;
}

// From Tooie's opening until Tooie brings him back to life. Kazooie's cutscenes show him
// as he was then, so there he lives.
bool bottles_is_dead(uint8_t* rdram, recomp_context* ctx) {
    if (!tooie_has_opened() || cutscene_map(rdram)) return false;
    Game game(rdram, ctx);
    game.call(kTooieFlag, kBottlesRevived);
    return game.result() == 0;
}

void set_own_text(uint32_t text, uint8_t tooie_portrait,
                  const std::vector<std::string>& boxes) {
    // As Tooie's own: how many entries, then each one's command, size and words. The
    // second list is for the box at the top of the screen, which stays shut.
    constexpr uint8_t kPortrait = 3;
    constexpr uint8_t kClose = 5;
    std::vector<uint8_t> out{static_cast<uint8_t>(boxes.size() + 1)};
    for (const std::string& words : boxes) {
        if (tooie_portrait < 0x80) out.push_back(kPortrait);
        out.insert(out.end(), {tooie_portrait, static_cast<uint8_t>(words.size() + 1)});
        out.insert(out.end(), words.begin(), words.end());
        out.push_back(0);
    }
    out.insert(out.end(), {kClose, 1, 0, 1, kClose, 1, 0});
    if (out.size() <= kLongestOwnText) g_texts[text] = std::move(out);
}

bool talking(Game& game) {
    game.call(kIsShowing);
    return game.result() != 0;
}

int32_t current_conversation(Game& game) {
    game.call(kShowing);
    const int32_t text = game.result() - static_cast<int32_t>(kTextBase);
    return text > 0 ? text : -1;
}

void close_conversation(Game& game, uint32_t text) {
    game.call(kCloseText, kTextBase + text);
}

bool say_once(Game& game, uint8_t* rdram, uint32_t flag, uint32_t mask) {
    return say_for_flag(game, rdram, flag, mask, kFirstTimeTexts, kProgressFlags);
}

bool say_once_this_session(Game& game, uint8_t* rdram, uint32_t flag,
                           uint32_t mask) {
    return say_for_flag(game, rdram, flag, mask, kSessionTexts, kVolatileFlags);
}

uint8_t menu_portrait(uint32_t kazooie_portrait) {
    if (kazooie_portrait >= kPortraitCount || !has_picture(kazooie_portrait)) return 0;
    auto at = std::ranges::find(g_menu_portraits, kazooie_portrait);
    if (at == g_menu_portraits.end()) {
        if (g_menu_portraits.size() == kMostMenuPortraits) return 0;
        at = g_menu_portraits.insert(at, kazooie_portrait);
    }
    return static_cast<uint8_t>(kMenuPortraits + (at - g_menu_portraits.begin()));
}

void set_portrait_voices(uint32_t index, std::vector<Voice> voices) {
    if (index >= kPortraitCount) return;
    if (voices.size() > 5) voices.resize(5);
    g_voices[index] = std::move(voices);
}

void start_dialog(std::span<const uint8_t> rom, bool portraits) {
    for (uint32_t i = 0; i < kPortraitCount; i++) {
        g_pictures[i] = portraits ? tooie_asset(portrait(i).sprite) : 0;
    }
    for (uint32_t text = kFirstText; text <= kLastText; text++) {
        const std::vector<uint8_t> asset = read_asset(rom, text);
        if (asset.empty()) continue;
        std::vector<uint8_t> words = convert_text(asset, has_picture);
        if (words.empty()) {
            std::fprintf(stderr, "[kazooie] cannot read text 0x%X\n", text);
            continue;
        }
        g_longest = std::max(g_longest, words.size());
        g_texts[text] = std::move(words);
    }
    std::fprintf(stderr, "[kazooie] %zu conversations\n", g_texts.size());
}

} // namespace tooie::kazooie

using namespace tooie::kazooie;

extern "C" int tooie_kz_text_load(uint8_t* rdram, recomp_context* ctx) {
    const auto number = static_cast<uint32_t>(ctx->r4);
    const auto text = g_texts.find(number - kTextBase);
    if (text == g_texts.end()) return 0;
    g_ghost_talks =
        g_ghost_texts.contains(number - kTextBase) || bottles_is_dead(rdram, ctx);
    // Tooie has one text loaded at a time.
    static gpr buffer = 0;
    if (buffer == 0) {
        const auto* const at =
            static_cast<uint8_t*>(recomp::alloc(rdram, g_longest));
        if (at == nullptr) return 0;
        buffer = address(static_cast<uint32_t>(at - rdram) + 0x80000000U);
    }
    for (size_t i = 0; i < text->second.size(); i++) {
        MEM_B(i, buffer) = static_cast<int8_t>(text->second[i]);
    }
    MEM_W(0, address(kLoadedText)) = static_cast<int32_t>(buffer);
    MEM_W(0, address(kLoadedTextNumber)) = static_cast<int32_t>(number);
    ctx->r2 = buffer;
    return 1;
}

extern "C" int tooie_kz_text_free(uint8_t* rdram, recomp_context*) {
    const auto number =
        static_cast<uint32_t>(MEM_W(0, address(kLoadedTextNumber)));
    if (!g_texts.contains(number - kTextBase)) return 0;
    MEM_W(0, address(kLoadedText)) = 0;
    MEM_W(0, address(kLoadedTextNumber)) = -1;
    return 1;
}

// Tooie's own function plays one of a character's sounds. It has just found the
// character's line in its table: a u16 picture, two offsets, where the sounds are and
// how many. This gives it one that is made like those.
extern "C" void tooie_kz_portrait_says(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t index = static_cast<uint32_t>(ctx->r4) - kPortraitBase;
    if (index >= kPortraitCount || g_voices[index].empty()) return;
    constexpr uint32_t kSounds = 0xC; // the size of a line
    constexpr uint32_t kSound = 8; // a s16 sound, a s16 volume and the pitch
    static std::array<gpr, kPortraitCount> lines{};
    gpr& line = lines[index];
    const std::vector<Voice>& voices = g_voices[index];
    if (line == 0) {
        const auto* const at = static_cast<uint8_t*>(
            recomp::alloc(rdram, kSounds + voices.size() * kSound));
        if (at == nullptr) { // the table's first character has its place
            ctx->r16 = ADD32(ctx->r16, -(static_cast<int32_t>(ctx->r4) * 0xC));
            return;
        }
        line = address(static_cast<uint32_t>(at - rdram) + 0x80000000U);
        MEM_W(0, line) = 0;
        MEM_W(4, line) = static_cast<int32_t>(line + kSounds);
        MEM_W(8, line) = 0;
        MEM_B(8, line) = static_cast<int8_t>(voices.size());
        for (size_t i = 0; i < voices.size(); i++) {
            const gpr sound = line + kSounds + i * kSound;
            MEM_H(0, sound) = static_cast<int16_t>(voices[i].sound);
            MEM_H(2, sound) = voices[i].volume;
            write_float(rdram, sound + 4, voices[i].pitch);
        }
    }
    ctx->r16 = line;
}

extern "C" int tooie_kz_portrait(uint8_t* rdram, recomp_context* ctx,
                                 int which) {
    const uint32_t in_menu = static_cast<uint32_t>(ctx->r4) - kMenuPortraits;
    if (in_menu < g_menu_portraits.size()) {
        ctx->r4 = kPortraitBase + g_menu_portraits[in_menu];
    }
    const uint32_t index = static_cast<uint32_t>(ctx->r4) - kPortraitBase;
    if (index >= kPortraitCount) return 0;
    if (index == kBottles && g_ghost_talks) {
        ctx->r4 = kGhostOfBottles; // and Tooie answers
        return 0;
    }
    const Portrait& info = portrait(index);
    const std::vector<Voice>& voices = g_voices[index];
    switch (which) {
    case 0: // to say one of them now; see tooie_kz_portrait_says
        if (voices.empty()) break;
        ctx->r4 = kPortraitBase + index;
        return 0;
    case 1: // its picture
    case 5: // its picture, 0 if there is none
        ctx->r2 = g_pictures[index];
        return 1;
    case 2: { // where the picture goes; Tooie's sit where Banjo's did
        const Portrait& banjo = portrait(0xC);
        MEM_B(0, ctx->r5) = static_cast<int8_t>(info.x - banjo.x);
        MEM_B(0, ctx->r6) = static_cast<int8_t>(info.y - banjo.y);
        return 1;
    }
    case 3: // how many sounds
        if (voices.empty()) break;
        ctx->r2 = voices.size();
        return 1;
    case 4: { // one of them
        if (voices.empty()) break;
        const Voice& voice =
            voices[std::min<size_t>(static_cast<uint32_t>(ctx->r5), voices.size() - 1)];
        MEM_H(0, ctx->r6) = static_cast<int16_t>(voice.sound);
        MEM_H(0, ctx->r7) = voice.volume;
        write_float(rdram, address(MEM_W(0x10, ctx->r29)), voice.pitch);
        return 1;
    }
    case 6: // whether it has a picture
        ctx->r2 = has_picture(index);
        return 1;
    default: break;
    }
    // Let Tooie answer for its own character.
    ctx->r4 = info.tooie_voice;
    return 0;
}
