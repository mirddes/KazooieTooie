#include "jigsaw_game.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <string_view>

#include "../kazooie_import.hpp"
#include "../kazooie_save.hpp"
#include "jigsaw_images.hpp"
#include "lair_progress.hpp"
#include "tooie_kazooie_jigsaw.h"

// What Tooie's temple does to start a challenge (its overlay sujiggy, entry 8), for a
// picture that isn't one of its own. All of it was read from Tooie's code.
namespace tooie::kazooie {
namespace {

gpr guest(uint32_t at) { return static_cast<gpr>(static_cast<int32_t>(at)); }

// Tooie's flags for the session that its jigsaw goes by.
constexpr uint32_t kRulesHeard = 0xD49;
constexpr uint32_t kWon = 0xD4D;
constexpr uint32_t kPlaying = 0xD4E;
constexpr uint32_t kOver = 0xD4F;
constexpr uint32_t kChallenge = 0xD50; // 4 bits
constexpr uint32_t kFails = 0xD57;     // 4 bits
constexpr uint32_t kExtraPrize = 0xD73;
constexpr uint32_t kTimerTaughtNow = 0xD74;
// And two of its file's, which are only read here.
constexpr uint32_t kTempleRulesHeard = 0x3E9;
constexpr uint32_t kTempleTimerTaught = 0x57B;
constexpr uint32_t kLairRulesHeard = kJigsawRulesFlag;

constexpr uint32_t kGetFlag = 0x800DA298;
constexpr uint32_t kClearFlag = 0x800DA524;
constexpr uint32_t kSetFlag = 0x800DA544;
constexpr uint32_t kPutFlag = 0x800DA3B8; // (flag, value)
constexpr uint32_t kPutBits = 0x800DA7A8; // (first, value, count)
constexpr uint32_t kMapOfChallenge = 0x8008A6B8;
constexpr uint32_t kExitOfChallenge = 0x8008A6C0;
constexpr uint32_t kComeBackTo = 0x800A9B8C; // (map, entrance)
constexpr uint32_t kPlayAway = 0x800A9BA0;   // (kind, map, entrance)
constexpr uint32_t kJigsawKind = 1;
constexpr uint32_t kMusicFade = 0x800FE844;
constexpr uint32_t kMusicGoesOn = 0x800FE734;
constexpr uint32_t kPlayMusic = 0x800FC6B0;
constexpr uint32_t kJigsawMusic = 0x2E;
constexpr uint32_t kHeapAlloc = 0x8001ACCC;
constexpr uint32_t kHeapFree = 0x8001B084;
constexpr uint32_t kActorData = 0x80100094; // (actor, 0)
constexpr uint32_t kTitle = 0x21C;          // in that: three lines
constexpr uint32_t kTitleLine = 0x1E;
constexpr uint32_t kTitleLines = 3;
constexpr uint32_t kNextKind = 0x80127761;    // until the fade has ended
constexpr uint32_t kComesBackTo = 0x8012776A; // the map given to kComeBackTo

// Double health isn't one of ten challenges. It is made as hard as the picture of a
// world that costs about as much, and is said to be the eleventh.
constexpr uint32_t kDoubleHealthLike = 4;

struct Info {
    uint8_t entrance; // on the podium, but for the last, which has none near it
    std::array<std::string_view, kTitleLines> title;
};
constexpr std::array<Info, kPictures> kInfo = {{
    {0x0A, {"MUMBO'S", "MOUNTAIN", ""}},
    {0x0B, {"TREASURE", "TROVE COVE", ""}},
    {0x0A, {"CLANKER'S", "CAVERN", ""}},
    {0x0B, {"BUBBLEGLOOP", "SWAMP", ""}},
    {0x0A, {"FREEZEEZY", "PEAK", ""}},
    {0x0A, {"GOBI'S", "VALLEY", ""}},
    {0x06, {"MAD MONSTER", "MANSION", ""}},
    {0x05, {"RUSTY BUCKET", "BAY", ""}},
    {0x0B, {"CLICK CLOCK", "WOOD", ""}},
    {0x0A, {"GRUNTY'S", "FINAL PICTURE", ""}},
    {0x02, {"DOUBLE", "HEALTH", ""}},
}};

struct Jigsaw {
    uint32_t picture = 0; // 0 for none
    uint32_t home = 0;    // the map of the podium, as Tooie numbers it
} g_jigsaw;
uint32_t g_last_picture = 0; // whose fails Tooie is counting
gpr g_room = 0;              // for the picture, while it is played

// Not left over from a jigsaw that was given up by leaving the game: Tooie's own come
// back to its temple.
bool ours(uint8_t* rdram) {
    return g_jigsaw.picture != 0 &&
           static_cast<uint32_t>(MEM_HU(0, guest(kComesBackTo))) == g_jigsaw.home;
}

bool flag(Game& game, uint32_t which) {
    game.call(kGetFlag, which);
    return game.result() != 0;
}

} // namespace

void start_jigsaw(const std::function<std::vector<uint8_t>(uint32_t)>& asset) {
    std::fprintf(stderr, "[kazooie] %u of %u pictures drawn for the jigsaw\n",
                 read_jigsaw_images(asset), kPictures);
}

bool jigsaw_ready(uint32_t picture) { return !jigsaw_image(picture).empty(); }

void begin_jigsaw(Game& game, uint8_t* rdram, uint32_t picture) {
    if (!jigsaw_ready(picture)) return;
    const uint32_t like =
        (picture == kDoubleHealthPicture ? kDoubleHealthLike : picture) - 1;
    g_jigsaw.picture = picture;
    g_jigsaw.home = tooie_map(static_cast<uint8_t>(current_kazooie_map(rdram)));
    g_room = 0;

    if (picture != g_last_picture) game.call(kPutBits, kFails, 0, 4);
    g_last_picture = picture;
    game.call(kClearFlag, kWon);
    game.call(kClearFlag, kOver);
    game.call(kClearFlag, kExtraPrize);
    game.call(kSetFlag, kPlaying);
    const bool rules_heard =
        save().flag(kLairRulesHeard) || flag(game, kTempleRulesHeard);
    game.call(kPutFlag, kRulesHeard, rules_heard ? 1 : 0);
    const bool timer_taught = flag(game, kTempleTimerTaught);
    game.call(kPutFlag, kTimerTaughtNow, timer_taught ? 1 : 0);
    game.call(kPutBits, kChallenge, like, 4);

    game.call(kMusicFade, 2);
    game.call(kMusicGoesOn, 1);
    game.call(kPlayMusic, kJigsawMusic);
    game.call(kComeBackTo, g_jigsaw.home, kInfo[picture - 1].entrance);
    game.call(kMapOfChallenge, like);
    const int32_t map = game.result();
    game.call(kExitOfChallenge, like);
    const int32_t entrance = game.result();
    game.call(kPlayAway, kJigsawKind, map, entrance);
    std::fprintf(stderr, "[kazooie] jigsaw of picture %u begins\n", picture);
}

bool jigsaw_running(uint8_t* rdram) {
    return ours(rdram) && MEM_BU(0, guest(kNextKind)) == kJigsawKind;
}

JigsawResult jigsaw_result(Game& game, uint8_t* rdram, uint32_t picture) {
    if (!ours(rdram) || g_jigsaw.picture != picture || !flag(game, kOver)) {
        return JigsawResult::None;
    }
    const bool won = flag(game, kWon);
    if (flag(game, kRulesHeard)) save().set_flag(kLairRulesHeard, true);
    // The temple would take these for its own challenge.
    for (const uint32_t done : {kWon, kPlaying, kOver}) game.call(kClearFlag, done);
    g_jigsaw = {};
    MEM_H(0, guest(kComesBackTo)) = 0;
    std::fprintf(stderr, "[kazooie] jigsaw of picture %u %s, %u Jiggies held\n", picture,
                 won ? "won" : "not won", jiggies_held(save()));
    return won ? JigsawResult::Won : JigsawResult::Lost;
}

} // namespace tooie::kazooie

using namespace tooie::kazooie;

extern "C" void tooie_kz_jigsaw_room(uint8_t* rdram, recomp_context* ctx) {
    if (!ours(rdram) || g_room != 0) return;
    const std::span<const uint16_t> image = jigsaw_image(g_jigsaw.picture);
    constexpr uint32_t kAlign = 64;
    {
        Game game(rdram, ctx);
        game.call(kHeapAlloc, image.size_bytes() + kAlign);
        g_room = game.result();
    }
    if (g_room == 0) return;
    const gpr at = guest((static_cast<uint32_t>(g_room) + kAlign - 1) & ~(kAlign - 1));
    for (size_t i = 0; i < image.size(); i++) {
        MEM_H(i * 2, at) = static_cast<int16_t>(image[i]);
    }
}

extern "C" void tooie_kz_jigsaw_leave(uint8_t* rdram, recomp_context* ctx) {
    if (g_room == 0) return;
    Game game(rdram, ctx);
    game.call(kHeapFree, g_room);
    g_room = 0;
}

// The temple's music goes on when Tooie comes back. The lair has its own.
extern "C" void tooie_kz_jigsaw_back(uint8_t* rdram, recomp_context* ctx) {
    if (!ours(rdram)) return;
    Game game(rdram, ctx);
    game.call(kMusicFade, 0);
    game.call(kMusicGoesOn, 0);
}

extern "C" int tooie_kz_jigsaw_picture(uint8_t* rdram, recomp_context* ctx) {
    if (g_room == 0 || !ours(rdram)) return 0;
    ctx->r2 = guest((static_cast<uint32_t>(g_room) + 63) & ~63U);
    return 1;
}

extern "C" void tooie_kz_jigsaw_title(uint8_t* rdram, recomp_context* ctx) {
    if (!ours(rdram)) return;
    const gpr jigsaw = ctx->r21;
    Game game(rdram, ctx);
    game.call(kActorData, jigsaw, 0);
    const gpr lines = guest(static_cast<uint32_t>(game.result()) + kTitle);
    const Info& info = kInfo[g_jigsaw.picture - 1];
    for (uint32_t line = 0; line < kTitleLines; line++) {
        const std::string_view words = info.title[line];
        for (uint32_t i = 0; i < kTitleLine; i++) {
            MEM_B(line * kTitleLine + i, lines) =
                i < words.size() ? static_cast<int8_t>(words[i]) : 0;
        }
    }
}

// Tooie counts the challenge from the number it was given.
extern "C" int tooie_kz_jigsaw_number(uint8_t* rdram, recomp_context* ctx) {
    constexpr uint32_t kNumber = 0x30; // what is asked for
    constexpr uint32_t kWonText = 0x14FA;
    constexpr uint32_t kLostText = 0x14FB;
    if (!ours(rdram) || static_cast<uint32_t>(ctx->r5) != kNumber) return 0;
    const uint32_t text = static_cast<uint32_t>(ctx->r6) >> 16;
    if (text != kWonText && text != kLostText) return 0;
    ctx->r2 = g_jigsaw.picture;
    return 1;
}
