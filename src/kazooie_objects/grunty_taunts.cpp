#include <random>

#include "../kazooie_actors.hpp"
#include "../kazooie_dialog.hpp"
#include "../kazooie_notes.hpp"
#include "../kazooie_save.hpp"
#include "game_call.hpp"
#include "lair_characters.hpp"

// Grunty's voice, heard now and then in her lair. From core2/code_4C020.c in
// the Banjo-Kazooie decompilation (github.com/n64decomp/banjo-kazooie, CC0).
//
// Kazooie does this for the map as a whole. Here an unseen object in each of
// the lair's rooms does it; the time and the next rhyme carry over between them.
namespace tooie::kazooie {
namespace {

// Ours. Kazooie's own object numbers stop at 0x3CB.
constexpr uint16_t kVoiceId = 0x3F1;
constexpr uint16_t kUnseenMarker = 0x158; // as for Tooie's unseen objects

constexpr uint32_t kLairLevel = 6;
constexpr uint32_t kFurnaceFun = 0x8E;
constexpr uint32_t kBattlements = 0x90;

constexpr uint32_t kFirstRhyme = 0xF86;
constexpr uint32_t kRhymesEnd = 0xFA5;
constexpr uint32_t kRhymesEndAfterQuiz = 0xF9D;
constexpr uint32_t kEscapeText = 0xF82; // her creatures have followed the player

constexpr uint32_t kQuizWon = kProgressFlags + 0xA6;
constexpr uint32_t kEscapeTold = kProgressFlags + 0xC1;
constexpr uint32_t kGruntyDefeated = kProgressFlags + 0xFC;
constexpr uint32_t kQuiet = kVolatileFlags + 0x16;
constexpr uint32_t kCreaturesEscaped = kVolatileFlags + 0x22;

constexpr float kFirstWait = 130.0F; // seconds
constexpr float kLongerEachTime = 60.0F;
constexpr float kLongestWait = 300.0F;

float g_waited = 0.0F;
float g_wait = kFirstWait;
uint32_t g_rhyme = 0; // the next one, 0 before the first

bool say(Game& game, uint8_t* rdram, uint32_t text, uint32_t mask) {
    Conversation talk;
    talk.text = text;
    talk.mask = mask;
    return start_conversation(game, rdram, talk);
}

void update(uint8_t* rdram, recomp_context* ctx) {
    if (save().flag(kGruntyDefeated)) return;
    Game game(rdram, ctx);
    g_waited += game.seconds();
    if (g_waited <= g_wait || save().flag(kQuiet)) return;

    const uint32_t end = save().flag(kQuizWon) ? kRhymesEndAfterQuiz : kRhymesEnd;
    if (g_rhyme == 0) {
        g_rhyme = kFirstRhyme + std::random_device{}() % (end - kFirstRhyme);
    }
    if (save().flag(kCreaturesEscaped)) {
        if (!say(game, rdram, kEscapeText, kTalkQueue)) return;
        save().set_flag(kEscapeTold, true);
        save().set_flag(kCreaturesEscaped, false);
    } else {
        if (talking(game) || !say(game, rdram, g_rhyme, 0)) return;
        g_rhyme++;
        if (g_rhyme >= end) g_rhyme = kFirstRhyme;
    }
    g_waited = 0.0F;
    g_wait += kLongerEachTime;
    if (g_wait > kLongestWait) g_wait = kFirstWait;
}

// The game still draws it when its place comes into view.
void draw(uint8_t*, recomp_context*) {}

} // namespace

std::vector<Record> taunt_records(uint32_t kazooie_map) {
    if (level_of_map(kazooie_map) != kLairLevel || kazooie_map == kFurnaceFun ||
        kazooie_map == kBattlements) {
        return {};
    }
    Record voice{};
    voice.category = 6; // an object
    voice.radius = 50;
    voice.value = 100;
    voice.id = layout_actor_id(kVoiceId);
    if (voice.id == 0) return {};
    return {voice};
}

void register_grunty_taunts() {
    ActorDef def;
    def.kazooie_id = kVoiceId;
    def.marker = kUnseenMarker;
    def.model = 0xFFFF;
    def.update = update;
    def.update_second = {};
    def.draw = draw;
    register_actor(def);
}

} // namespace tooie::kazooie
