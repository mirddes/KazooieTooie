#include "switches.hpp"

#include <array>
#include <cstdio>
#include <map>

#include "../kazooie_actors.hpp"
#include "../kazooie_layout.hpp"
#include "../kazooie_models.hpp"
#include "../kazooie_save.hpp"
#include "door_scene.hpp"
#include "object_ids.hpp"
#include "object_tools.hpp"

// Kazooie's witch switches, from core2/code_4C020.c. The record is that of
// Tooie's drawbridge switches, which are the same kind of thing.
namespace tooie::kazooie {
namespace {

enum State : uint32_t { kUp = 1, kGoingDown = 2, kDown = 3 };

constexpr uint32_t kBuster = actor::kOwnA;
constexpr uint32_t kPlayerHeight = actor::kOwnB;
constexpr uint32_t kPlayerFalls = actor::kOwnC;
constexpr uint16_t kSwitchMarker = 0x343;
constexpr uint16_t kGobisSwitch = 0x256;

std::map<uint32_t, uint32_t> g_flags; // by Kazooie's object number

// From func_80332E08 in core2/code_ABC00.c.
struct SwitchJiggy {
    uint8_t map;
    uint8_t number;
    uint16_t place; // the object that stands there
    uint16_t scene_place; // and where it is during the switch's scene
    std::array<uint8_t, 2> flags; // of file progress, both needed
};
constexpr std::array kJiggies = {
    SwitchJiggy{0x69, 0x34, 0x205, 0x205, {0x18, 0x18}}, // Mumbo's Mountain
    SwitchJiggy{0x6F, 0x39, 0x207, 0x207, {0x19, 0x19}},
    SwitchJiggy{0x6D, 0x36, 0x209, 0x20A, {0x1A, 0x1A}},
    SwitchJiggy{0x76, 0x3B, 0x20C, 0x20C, {0x1C, 0x1C}},
    SwitchJiggy{0x79, 0x3C, 0x238, 0x238, {0x46, 0x46}},
    SwitchJiggy{0x6A, 0x35, 0x190, 0x190, {0x9C, 0x9D}},
};
std::map<uint32_t, Vec> g_places; // by the object that stands there

constexpr uint32_t kFirstActor = 0x801067C4;
constexpr uint32_t kNextActor = 0x8010682C;
constexpr uint32_t kObjects = 0x80136EE0; // the list of them, 0 without one

uint32_t flag_of(const Thing& thing) {
    const uint32_t id = actor_id(thing.memory(), thing.actor());
    const auto found = g_flags.find(id - kActorBase);
    return found == g_flags.end() ? 0 : kProgressFlags + found->second;
}

void press(Thing& thing) {
    thing.sound(0x90);
    thing.set_state(kGoingDown);
}

void update(uint8_t* rdram, recomp_context* ctx) {
    Thing thing(rdram, ctx);
    thing.watch_for_buster(kBuster);
    const bool struck = thing.buster_strikes(kPlayerHeight, kPlayerFalls, kSwitchReach,
                                             kSwitchTop);
    if (thing.state() == kUp && save().flag(flag_of(thing))) {
        thing.set_state(kDown); // pressed on an earlier visit
    } else if (thing.state() == kUp && struck) {
        press(thing);
    } else if (thing.state() == kGoingDown && thing.animation_done()) {
        thing.set_state(kDown);
        save().set_flag(flag_of(thing), true);
        start_switch_scene(rdram, flag_of(thing) - kProgressFlags);
    }
}

void on_message(uint8_t* rdram, recomp_context* ctx) {
    const bool stood_on = static_cast<uint32_t>(ctx->r5) == kStoodOn;
    if (stood_on) {
        Thing thing(rdram, ctx);
        if (thing.state() == kUp && thing.buster_landed(kBuster)) {
            press(thing); // if the strike itself was missed
        }
    }
    ctx->r2 = stood_on;
}

} // namespace

void read_switch_jiggy(uint32_t kazooie_map, const Record& record) {
    for (const SwitchJiggy& jiggy : kJiggies) {
        if (jiggy.map != kazooie_map || record.category != 6 ||
            (jiggy.place != record.id && jiggy.scene_place != record.id)) {
            continue;
        }
        g_places[record.id] = {static_cast<float>(record.position[0]),
                                  static_cast<float>(record.position[1]),
                                  static_cast<float>(record.position[2])};
    }
}

void update_switch_jiggies(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t map = current_kazooie_map(rdram);
    if (map == 0 || switch_scene_waits()) return;
    if (MEM_W(0, static_cast<gpr>(static_cast<int32_t>(kObjects))) == 0) return;
    for (const SwitchJiggy& jiggy : kJiggies) {
        if (jiggy.map != map || save().flag(kJiggyFlags + jiggy.number)) continue;
        if (!save().flag(kProgressFlags + jiggy.flags[0]) ||
            !save().flag(kProgressFlags + jiggy.flags[1])) {
            continue;
        }
        auto place = g_places.find(switch_scene_shows() ? jiggy.scene_place : jiggy.place);
        if (place == g_places.end()) place = g_places.find(jiggy.place);
        if (place == g_places.end()) continue;
        StackRoom room(ctx);
        Game game(rdram, ctx);
        bool there = false;
        const uint32_t id = layout_actor_id(kJiggyId);
        game.call(kFirstActor, room.vector(0));
        for (gpr other = game.result(); other != 0 && !there; other = game.result()) {
            there = actor_id(rdram, other) == id &&
                    MEM_W(actor::kNumber, other) == jiggy.number;
            game.call(kNextActor, room.vector(0));
        }
        if (there) continue;
        game.set_vector(place->second.x, place->second.y, place->second.z);
        const gpr made = spawn_jiggy(game, rdram, jiggy.number, game.vector());
        std::fprintf(stderr, "[kazooie] switch Jiggy 0x%X at %.0f, %.0f, %.0f: %s\n",
                     jiggy.number, place->second.x, place->second.y, place->second.z,
                     made != 0 ? "made" : "NOT MADE");
    }
}

void register_witch_switch(uint16_t kazooie_id, uint16_t progress_flag) {
    g_flags[kazooie_id] = progress_flag;
    const uint16_t press = tooie_asset(0xD4);
    ActorDef def;
    def.kazooie_id = kazooie_id;
    def.marker = kSwitchMarker;
    def.model = tooie_asset(0x4DC);
    def.start_state = kUp;
    def.animations = {{}, {}, {0.15F, press, kOnce}, {0.15F, press, kFrozenAtEnd}};
    def.update = update;
    def.draw = 0x80101870U;
    def.flags_24 = kSolid | kBendsAtPoints;
    if (kazooie_id == kGobisSwitch) def.flags_24 |= kReachesFar; // as in Kazooie
    def.function_2c = kDefaultMessages;
    def.flags_3c = kUsualFlags | kNoContact;
    def.on_message = on_message;
    register_actor(def);
}

} // namespace tooie::kazooie
