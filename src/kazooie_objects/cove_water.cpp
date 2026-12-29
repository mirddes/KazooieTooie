#include "cove_water.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

#include "../kazooie_actors.hpp"
#include "../kazooie_import.hpp"
#include "../kazooie_models.hpp"
#include "../kazooie_save.hpp"
#include "collectables.hpp"
#include "door_scene.hpp"
#include "lair_game.hpp"
#include "object_tools.hpp"
#include "tooie_kazooie_lair.h"

// Treasure Trove Cove's sandcastle is full of water until Leaky, the bucket beside
// it, has been given two eggs. From src/TTC/ch/leaky.c and src/TTC/ma/castle.c in
// the Banjo-Kazooie decompilation (github.com/n64decomp/banjo-kazooie).
namespace tooie::kazooie {
namespace {

constexpr uint32_t kCove = 0x07;
constexpr uint32_t kCastle = 0x0A;
constexpr uint32_t kDrained = kLevelFlags + 2;
constexpr uint32_t kDraining = kLevelFlags + 5; // the scene is on

constexpr uint32_t kLowWater = 0x12C; // the Cove's pool, and the castle's floor
constexpr uint32_t kHighWater = 0x131;
constexpr int32_t kPoolGone = -600;
constexpr int32_t kCastleGone = -500;

// The scene, in seconds.
constexpr float kPoolViewAt = 0.5F;
constexpr float kPoolSeconds = 4.0F;
constexpr float kPoolLeavesAt = 2.5F;
constexpr uint32_t kPoolView = 7;
constexpr float kCastleSeconds = 10.0F;
constexpr float kCastleLeavesAt = 2.0F;
constexpr uint32_t kCastleView = 1;
constexpr uint32_t kCastleEntrance = 1;
constexpr uint32_t kBesideLeaky = 1;
constexpr uint32_t kOutsideCastle = 3;

// The way out of the flooded castle. Its door is a sphere low in the doorway, which
// a player who swims against the boards above it never reaches. So with the water
// up the whole doorway counts, at any height. The way in puts the player at z 1110.
constexpr float kDoorwayFrom = 1200.0F; // z
constexpr float kDoorwayHalf = 300.0F;  // x, to both sides

struct State {
    uint32_t map = 0;
    float seconds = 0.0F;
    bool scene = false;
    bool held = false;
    bool left = false;
    bool reported = false;
} g_state;
bool g_drain = false; // Leaky has finished talking

// How far down the water is after `seconds` of `whole`.
int32_t lowered(int32_t by, float seconds, float whole) {
    return static_cast<int32_t>(static_cast<float>(by) *
                                std::min(seconds / whole, 1.0F));
}

// --- Leaky

constexpr uint16_t kLeaky = 0x1E;
constexpr uint16_t kLeakyModel = 0x51A;
constexpr uint16_t kLeakyIdle = 0x239;
constexpr uint16_t kEggTargetMarker = 0x155; // only eggs can hurt it
constexpr uint32_t kEggs = actor::kNumber;
constexpr uint32_t kMet = actor::kOwnA;
constexpr int32_t kEggsWanted = 2;
constexpr uint32_t kGreeting = 0xA1A;
constexpr uint32_t kThanks = 0xA28;
constexpr uint32_t kThanksMask = 0x2A;
constexpr uint32_t kEggTune = 0x2B;
constexpr uint32_t kFanfare = 0x2D;
constexpr float kFanfareAfter = 15.0F; // frames
enum Step : int32_t { kNew = 0, kLeaking = 1, kTalking = 2, kBack = 3, kDone = 4 };

// Tooie's own test for eggs was seen to miss him, so eggs beside him count as well.
// His model has one small ball for being hit, in the opening: these are its middle
// and its size, with an egg's added.
constexpr uint32_t kLastEgg = actor::kOwnB; // marker of the one that counted, or 0
constexpr float kHitHeight = 52.0F;
constexpr float kHitReach = 36.0F + 38.0F;

bool is_egg(uint8_t* rdram, gpr marker) {
    constexpr uint32_t kMarkerKind = 0x24;
    const uint32_t kind = MEM_HU(kMarkerKind, marker) >> 6;
    return (kind >= 0x26C && kind <= 0x270) || kind == 0x27F;
}

void take_egg(Thing& leaky, gpr egg, const char* how) {
    if (leaky.word(actor::kStep) != kLeaking || leaky.word(kEggs) >= kEggsWanted ||
        leaky.word(kLastEgg) == static_cast<int32_t>(egg)) {
        return;
    }
    leaky.set_word(kLastEgg, static_cast<int32_t>(egg));
    leaky.set_word(kEggs, leaky.word(kEggs) + 1);
    leaky.music(kEggTune);
    std::fprintf(stderr, "[leaky] egg %d, %s\n", leaky.word(kEggs), how);
}

void look_for_eggs(Thing& leaky) {
    uint8_t* const rdram = leaky.memory();
    Vec opening = leaky.position();
    opening.y += kHitHeight;
    gpr found = 0;
    bool last_is_here = false;
    leaky.each_actor([&](gpr actor) {
        const gpr marker = MEM_W(actor::kMarker, actor);
        if (!is_egg(rdram, marker) ||
            distance(position_of(rdram, actor), opening) > kHitReach) {
            return;
        }
        if (static_cast<int32_t>(marker) == leaky.word(kLastEgg)) {
            last_is_here = true;
        } else {
            found = marker;
        }
    });
    if (found != 0) {
        take_egg(leaky, found, "beside him");
    } else if (!last_is_here) {
        leaky.set_word(kLastEgg, 0); // the game uses markers again
    }
}

void leaky_update(uint8_t* rdram, recomp_context* ctx) {
    Thing leaky(rdram, ctx);
    switch (leaky.word(actor::kStep)) {
    case kNew:
        if (save().flag(kDraining)) {
            save().set_flag(kDraining, false);
            leaky.set_number(actor::kTimer, kFanfareAfter);
            leaky.set_word(actor::kStep, kBack);
        } else {
            leaky.set_word(actor::kStep, save().flag(kDrained) ? kDone : kLeaking);
        }
        break;
    case kLeaking:
        look_for_eggs(leaky);
        if (leaky.word(kEggs) >= kEggsWanted) {
            if (!leaky.say(kThanks, kThanksMask,
                           [](Game&, uint8_t*, gpr) { g_drain = true; })) {
                break;
            }
            save().set_flag(kDrained, true);
            leaky.set_word(actor::kStep, kTalking);
        } else if (leaky.word(kMet) == 0 && leaky.player_within(250.0F) &&
                   !leaky.player_within(160.0F) && leaky.remark(kGreeting)) {
            leaky.set_word(kMet, 1);
        }
        break;
    case kBack:
        leaky.set_number(actor::kTimer, leaky.number(actor::kTimer) - leaky.frames());
        if (leaky.number(actor::kTimer) > 0.0F) break;
        leaky.music(kFanfare);
        leaky.set_word(actor::kStep, kDone);
        break;
    default: break;
    }
}

void leaky_message(uint8_t* rdram, recomp_context* ctx) {
    const auto message = static_cast<uint32_t>(ctx->r5);
    const bool hit = message == kHurt || message == kKilled;
    const gpr by = ctx->r6;
    if (hit) {
        Thing leaky(rdram, ctx);
        leaky.restore_health();
        take_egg(leaky, by, "hit");
    }
    ctx->r2 = message == kTouched || hit;
}

} // namespace

void register_leaky() {
    ActorDef def;
    def.kazooie_id = kLeaky;
    def.marker = kEggTargetMarker;
    def.model = tooie_asset(kLeakyModel);
    if (def.model == 0) return;
    def.animations = {{}, {2.5F, tooie_asset(kLeakyIdle)}};
    def.update = leaky_update;
    def.flags_24 = kSolid;
    def.function_2c = kDefaultMessages;
    def.flags_3c = kUsualFlags;
    def.on_message = leaky_message;
    register_actor(def);
}

void update_cove_water(uint8_t* rdram, recomp_context* ctx, gpr position,
                       gpr angles) {
    const uint32_t map = current_kazooie_map(rdram);
    if (map != g_state.map) {
        g_state = {}; // a player's hold ends with the map
        g_state.map = map;
        g_drain = false;
        g_state.scene = map == kCastle && save().flag(kDraining);
    }
    if (map != kCove && map != kCastle) return;
    Game game(rdram, ctx);
    if (map == kCove && g_drain) {
        g_drain = false;
        g_state.scene = true;
        g_state.seconds = 0.0F;
    }
    if (g_state.scene) g_state.seconds += std::min(game.seconds(), 0.1F);

    const auto lower = [&](uint32_t mesh, int32_t by) {
        const gpr water = map_water(game, rdram, mesh);
        if (water == 0) return; // the room isn't ready
        set_water_height(rdram, water, by);
        if (g_state.reported) return;
        g_state.reported = true;
        std::fprintf(stderr, "[cove] map 0x%X: water 0x%X goes down, scene %d\n", map, mesh,
                     g_state.scene ? 1 : 0);
    };
    if (map == kCove) {
        if (g_state.scene) {
            lower(kLowWater, lowered(kPoolGone, g_state.seconds, kPoolSeconds));
        } else if (save().flag(kDrained) && !g_state.left) {
            lower(kLowWater, kPoolGone);
        }
    } else if (g_state.scene) {
        lower(kHighWater, lowered(kCastleGone, g_state.seconds, kCastleSeconds));
    } else {
        lower(save().flag(kDrained) ? kHighWater : kLowWater, kCastleGone);
    }

    if (!player_in_room(rdram)) return;
    if (map == kCastle && !g_state.scene && !save().flag(kDrained) && !g_state.left) {
        const Vector player = player_position(game, rdram);
        if (player.z > kDoorwayFrom && std::abs(player.x) < kDoorwayHalf) {
            g_state.left = true;
            go_to_map(game, kCove, kOutsideCastle);
        }
    }
    if (!g_state.scene) return;
    if (!g_state.held) {
        g_state.held = true;
        hold_player(game);
    }
    const bool cove = map == kCove;
    if (!cove) show_player(game, rdram, false); // only there to load the room
    if (!cove || g_state.seconds >= kPoolViewAt) {
        std::array<float, 3> at{};
        std::array<float, 3> turn{};
        if (still_view(map, cove ? kPoolView : kCastleView, at.data(), turn.data())) {
            for (uint32_t i = 0; i < 3; i++) {
                write_float(rdram, position + i * 4, at[i]);
                write_float(rdram, angles + i * 4, turn[i]);
            }
        }
    }
    if (g_state.left || g_state.seconds < (cove ? kPoolLeavesAt : kCastleLeavesAt)) return;
    g_state.left = true;
    if (cove) {
        save().set_flag(kDraining, true);
        go_to_map(game, kCastle, kCastleEntrance);
    } else {
        go_to_map(game, kCove, kBesideLeaky);
    }
}

bool cove_air_rests(uint8_t* rdram) {
    const uint32_t map = current_kazooie_map(rdram);
    return (map == kCove || map == kCastle) && save().flag(kDraining);
}

} // namespace tooie::kazooie

// baairbar_entrypoint_0 (player, 1 to use up air or 2 to get it back). Kazooie leaves
// the air alone in this scene as well (src/core2/code_BEF20.c).
extern "C" int tooie_kz_air_rests(uint8_t* rdram, recomp_context*) {
    return tooie::kazooie::cove_air_rests(rdram) ? 1 : 0;
}
