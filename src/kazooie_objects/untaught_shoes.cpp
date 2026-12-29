#include <array>
#include <cstdint>

#include "../kazooie_dialog.hpp"
#include "../kazooie_forms/forms.hpp"
#include "../kazooie_save.hpp"
#include "object_tools.hpp"
#include "tooie_kazooie.h"

// The Turbo Trainers and Wading Boots before Bottles has taught them, in a file
// that began in Kazooie. Coming near them makes him say that he has to be found
// first, once each time a file is played. From ch/trainers.c and
// ch/wadingboots.c in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0).
//
// The shoes are Tooie's own object, which knows such words for its other shoes
// but has none for these two. In Tooie's Spiral Mountain it is Bottles' ghost who
// says them.
namespace tooie::kazooie {
namespace {

constexpr uint32_t kTooiesMountain = 0xAF;
constexpr uint32_t kCurrentMap = 0x80132DC2;
constexpr uint32_t kTooieFlag = 0x800DA298; // (flag)
constexpr uint32_t kBottlesRevived = 0x3B;  // takes his body off the mountain

constexpr uint32_t kWhichShoes = 0x2C; // word of the object
constexpr float kNear = 250.0F;

constexpr uint32_t kMoveLearned = 0x800C6E38; // (move)

struct Shoes {
    uint32_t text;
    uint32_t said; // volatile flag
    uint32_t move;
};
// By kWhichShoes. Tooie's others come after these.
constexpr std::array<Shoes, 2> kShoes = {{
    {0xDA4, 0xF, 0x11}, // Turbo Trainers
    {0xDA5, 0x10, 0xE}, // Wading Boots
}};

// Tooie's molehills (chmole_training).
constexpr uint32_t kTopic = 0x54;     // float: what is being explained
constexpr uint32_t kFirstShoes = 0x15; // the topics are in the order of kShoes
constexpr uint32_t kTalkStep = 0x58;  // float, for sumole's entry 17
constexpr float kUntilClosed = 2.0F;  // the step that waits until no words are on screen
constexpr uint32_t kSameAsTheirs = 7; // what the molehill's own talks are shown with

bool g_words_added = false; // to the explanation that is on screen

} // namespace
} // namespace tooie::kazooie

using namespace tooie::kazooie;

extern "C" void tooie_kz_shoes_untaught(uint8_t* rdram, recomp_context* ctx,
                                        gpr actor) {
    if (save().start_kind() == StartKind::Tooie) return;
    const bool on_tooies_mountain =
        MEM_HU(0, static_cast<gpr>(static_cast<int32_t>(kCurrentMap))) == kTooiesMountain;
    if (!on_tooies_mountain && current_kazooie_map(rdram) == 0) return;
    const auto which = static_cast<uint32_t>(MEM_W(kWhichShoes, actor));
    if (which >= kShoes.size()) return;
    const uint32_t said = kVolatileFlags + kShoes[which].said;
    if (save().flag(said)) return;

    Thing shoes(rdram, ctx, actor);
    if (!shoes.player_within(kNear)) return;
    if (player_form(rdram, static_cast<uint32_t>(shoes.player())) !=
        static_cast<uint32_t>(Form::Banjo)) {
        return;
    }
    Conversation talk;
    talk.text = kShoes[which].text;
    if (on_tooies_mountain) {
        shoes.game().call(kTooieFlag, kBottlesRevived);
        talk.ghost_of_bottles = shoes.game().result() == 0;
    }
    if (start_conversation(shoes.game(), rdram, talk)) save().set_flag(said, true);
}

// When Tooie's Bottles has explained a pair of shoes that has to be learned from
// Kazooie's, the words about finding him follow, and the talk goes on until they are
// over too.
extern "C" void tooie_kz_lesson_over(uint8_t* rdram, recomp_context* ctx) {
    if (ctx->r2 == 0) return;
    if (g_words_added) {
        g_words_added = false;
        return;
    }
    if (save().start_kind() != StartKind::KazooieOpen) return;
    const gpr hill = ctx->r16;
    const auto which =
        static_cast<uint32_t>(read_float(rdram, hill + kTopic)) - kFirstShoes;
    if (which >= kShoes.size()) return;
    {
        Game game(rdram, ctx);
        game.call(kMoveLearned, kShoes[which].move);
        if (game.result() != 0) return;
        game.call(kTooieFlag, kBottlesRevived);
        Conversation talk;
        talk.text = kShoes[which].text;
        talk.mask = kSameAsTheirs;
        talk.look_at = hill + actor::kPosition;
        talk.ghost_of_bottles = game.result() == 0;
        if (!start_conversation(game, rdram, talk)) return;
    }
    g_words_added = true;
    write_float(rdram, hill + kTalkStep, kUntilClosed);
    ctx->r2 = 0;
}
