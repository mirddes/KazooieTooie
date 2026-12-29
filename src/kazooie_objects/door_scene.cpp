#include "door_scene.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <numbers>
#include <utility>

#include "../kazooie_actors.hpp"
#include "../kazooie_dialog.hpp"
#include "../kazooie_import.hpp"
#include "../kazooie_save.hpp"
#include "../kazooie_scenes.hpp"
#include "cheato_scene.hpp"
#include "collectables.hpp"
#include "cove_water.hpp"
#include "lair.hpp"
#include "lair_game.hpp"
#include "lair_progress.hpp"
#include "mumbos_mountain.hpp"
#include "object_tools.hpp"
#include "switches.hpp"
#include "tooie_kazooie_lair.h"

// From func_802D5178 and func_802D6264 in src/core2/code_4C020.c, and the lists
// of camera cuts in src/core2/code_33F90.c, in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0). The places the camera stands are in
// the maps, and are read from the player's ROM.
namespace tooie::kazooie {
namespace {

struct Cut {
    float at; // seconds
    uint8_t view;
};
struct Scene {
    uint8_t picture;
    uint8_t map;          // the one with the door
    uint8_t seen_flag;    // file progress
    uint8_t back_to;      // entrance beside the picture
    float opens_at;       // seconds
    float ends_at;
    std::array<Cut, 3> cuts;
};
constexpr uint8_t kNone = 0xFF;
constexpr std::array kScenes = {
    Scene{1, 0x69, 0x28, 0xA, 1.33F, 7.0F, {{{0, 12}, {1.3F, 13}, {4, 3}}}},
    Scene{2, 0x6D, 0x29, 0xB, 0.33F, 7.3F, {{{0, 2}, {1.3F, 3}, {4, 11}}}},
    Scene{3, 0x70, 0x2A, 0xA, 0.33F, 7.3F, {{{0, 6}, {1.3F, 7}, {4, 20}}}},
    Scene{4, 0x72, 0x2B, 0xB, 0.33F, 7.2F, {{{0, 0}, {1.3F, 1}, {3.8F, 12}}}},
    Scene{5, 0x6F, 0x2C, 0xA, 0.33F, 7.2F, {{{0, 3}, {1.3F, 4}, {3.8F, 32}}}},
    Scene{6, 0x6E, 0x2D, 0xA, 0.6F, 10.1F, {{{0, 0}, {1.9F, 1}, {5.6F, 13}}}},
    Scene{7, 0x75, 0x2E, 0x6, 0.33F, 7.2F, {{{0, 0}, {1.3F, 1}, {3.8F, 4}}}},
    Scene{8, 0x77, 0x2F, 0x5, 0.33F, 7.2F, {{{0, 3}, {1.3F, 4}, {3.8F, 19}}}},
    Scene{9, 0x79, 0x30, 0xB, 0.33F, 8.0F, {{{0, 0}, {1.3F, 1}, {3.8F, 13}}}},
    Scene{10, 0x93, 0xE2, 0xA, 1.33F, 5.0F,
          {{{0, 6}, {1.3F, 16}, {5, kNone}}}},
};

// The same for a witch switch, which is known by its flag and not by a picture.
// The cuts are from the list that __baMarker_8028BB1C names in ba/marker.c.
constexpr uint8_t kNoPicture = 0;
struct SwitchScene {
    uint8_t flag; // file progress
    // Kazooie's camera for Mumbo's Mountain stands behind a wall of the room, which
    // it doesn't draw from that side. Here the wall is drawn, so the camera goes this
    // much further along its own line of sight.
    float forward;
    float jiggy_at; // seconds into the shot
    Scene scene;
};
constexpr std::array kSwitchScenes = {
    // Mumbo's Mountain, Treasure Trove Cove, Clanker's Cavern, Bubblegloop Swamp
    SwitchScene{0x18, 450.0F, 1.0F, {kNoPicture, 0x69, 0, 0x4, 0.0F, 4.0F,
                       {{{0, 0}, {4, kNone}, {4, kNone}}}}},
    SwitchScene{0x1A, 0.0F, 1.0F, {kNoPicture, 0x6D, 0, 0x14, 0.0F, 2.5F,
                       {{{0, 0}, {0.8F, 1}, {2.5F, kNone}}}}},
    SwitchScene{0x9A, 0.0F, 1.0F, {kNoPicture, 0x6A, 0, 0x14, 0.0F, 1.3F,
                       {{{0, 0xD}, {1.3F, kNone}, {1.3F, kNone}}}}},
    SwitchScene{0x9F, 0.0F, 1.0F, {kNoPicture, 0x71, 0, 0x14, 0.0F, 3.2F,
                       {{{0, 0xB}, {0.8F, 0xC}, {3.2F, kNone}}}}},
    // Freezeezy Peak, Gobi's Valley, Mad Monster Mansion
    SwitchScene{0x47, 0.0F, 1.0F, {kNoPicture, 0x6F, 0, 0x15, 0.0F, 3.3F,
                       {{{0, 5}, {1.2F, 6}, {3.3F, kNone}}}}},
    SwitchScene{0xA0, 0.0F, 1.0F, {kNoPicture, 0x6E, 0, 0x14, 0.0F, 3.0F,
                       {{{0, 2}, {0.8F, 3}, {3, kNone}}}}},
    SwitchScene{0x19, 0.0F, 1.0F, {kNoPicture, 0x6F, 0, 0x14, 0.0F, 4.0F,
                       {{{0, 0}, {4, kNone}, {4, kNone}}}}},
    // Rusty Bucket Bay, Click Clock Wood
    SwitchScene{0x1C, 0.0F, 1.0F, {kNoPicture, 0x76, 0, 0xE, 0.0F, 4.0F,
                       {{{0, 0}, {4, kNone}, {4, kNone}}}}},
    SwitchScene{0x46, 0.0F, 1.0F, {kNoPicture, 0x79, 0, 0x15, 0.0F, 4.0F,
                       {{{0, 2}, {1.5F, 3}, {4, kNone}}}}},
    // Both eyes in Clanker's room have been pressed. This one is in the same room.
    SwitchScene{0x9D, 0.0F, 0.0F, {kNoPicture, 0x6A, 0, 0, 0.0F, 2.5F,
                       {{{0, 0xE}, {2.5F, kNone}, {2.5F, kNone}}}}},
};
constexpr float kSwitchDelay = 1.0F;       // from the press to leaving

constexpr uint32_t kDoorRoomEntrance = 1; // every room we travel to has it
constexpr float kGivesUpAfter = 15.0F; // seconds, if a room never comes

struct View {
    Vector at;
    Vector angles; // pitch, yaw and roll
};
std::map<std::pair<uint32_t, uint32_t>, View> g_views; // by map and number

enum class Step { Off, Waiting, Going, Showing, Returning };
struct State {
    Step step = Step::Off;
    const Scene* scene = nullptr;
    uint8_t home = 0; // the map with the picture
    bool holding = false;
    bool hidden = false;
    bool asked = false; // for the next room
    bool last_view = false; // on the way back
    float seconds = 0.0F;
} g_state;

struct Expected {
    uint32_t picture = 0;
    uint32_t map = 0; // forgotten if the player leaves it
} g_expected;

uint32_t g_views_drawn = 0; // for the test

const Scene* scene_of(uint32_t picture) {
    const auto found = std::find_if(kScenes.begin(), kScenes.end(),
                                    [&](const Scene& s) { return s.picture == picture; });
    return found == kScenes.end() ? nullptr : &*found;
}

float float_at(std::span<const uint8_t> data, size_t at) {
    const uint32_t bits = static_cast<uint32_t>(data[at]) << 24 |
                          static_cast<uint32_t>(data[at + 1]) << 16 |
                          static_cast<uint32_t>(data[at + 2]) << 8 | data[at + 3];
    return std::bit_cast<float>(bits);
}

bool sensible(const Vector& v, float most) {
    const auto fine = [&](float x) { return std::isfinite(x) && std::abs(x) <= most; };
    return fine(v.x) && fine(v.y) && fine(v.z);
}

// The view that is on now. Null if the map doesn't have it.
const View* view_now() {
    const View* view = nullptr;
    for (const Cut& cut : g_state.scene->cuts) {
        if (cut.at > g_state.seconds && !g_state.last_view) break;
        const auto found = g_views.find({g_state.scene->map, cut.view});
        if (found != g_views.end()) view = &found->second;
    }
    return view;
}

float jiggy_time() {
    for (const SwitchScene& shown : kSwitchScenes) {
        if (&shown.scene == g_state.scene) return shown.jiggy_at;
    }
    return 0.0F;
}

void hold(Game& game, bool wanted) {
    if (wanted == g_state.holding) return;
    g_state.holding = wanted;
    if (wanted) {
        hold_player(game);
    } else {
        release_player(game);
    }
}

// The player waits in the room that is shown, and is not part of the picture.
void hide_player(Game& game, uint8_t* rdram, bool hidden) {
    constexpr uint32_t kPlayers = 0x80135490;
    constexpr uint32_t kCurrentPlayer = 0x800F54E4;
    constexpr uint32_t kSetVisible = 0x800A3544; // (player record, whether)
    if (!hidden && !g_state.hidden) return;
    game.call(kCurrentPlayer);
    const gpr record = MEM_W(
        0, static_cast<gpr>(static_cast<int32_t>(kPlayers + game.result() * 4)));
    if (record == 0) return;
    game.call(kSetVisible, record, hidden ? 0 : 1);
    g_state.hidden = hidden;
}

void next(Step step) {
    g_state.step = step;
    g_state.seconds = 0.0F;
    g_state.asked = false;
}

// Asks for a room once, and says when the player is in it.
bool arrive(Game& game, uint32_t here, uint8_t map, uint32_t entrance) {
    if (!g_state.asked) {
        g_state.asked = true;
        go_to_map(game, map, entrance);
    }
    return here == map;
}

} // namespace

void read_door_views(uint32_t map, std::span<const uint8_t> layout) {
    // A view that stays put: 01 number(2) 02 02, 01 position, 02 angles, 00.
    constexpr size_t kSize = 32;
    for (size_t at = 0; at + kSize <= layout.size(); at++) {
        const auto node = layout.subspan(at, kSize);
        if (node[0] != 1 || node[1] != 0 || node[3] != 2 || node[4] != 2 ||
            node[5] != 1 || node[18] != 2 || node[31] != 0) {
            continue;
        }
        const View view{{float_at(node, 6), float_at(node, 10), float_at(node, 14)},
                        {float_at(node, 19), float_at(node, 23), float_at(node, 27)}};
        if (!sensible(view.at, 20000.0F) || !sensible(view.angles, 360.0F)) continue;
        g_views.insert({{map, node[2]}, view});
        static const bool listed = std::getenv("KT_LISTVIEWS") != nullptr;
        if (listed) {
            std::fprintf(stderr, "[kazooie] view %u of map 0x%X: %.0f, %.0f, %.0f turned "
                                 "%.0f, %.0f, %.0f\n",
                         node[2], map, view.at.x, view.at.y, view.at.z, view.angles.x,
                         view.angles.y, view.angles.z);
        }
    }
}

bool still_view(uint32_t map, uint32_t number, float position[3], float angles[3]) {
    const auto found = g_views.find({map, number});
    if (found == g_views.end()) return false;
    const View& view = found->second;
    position[0] = view.at.x;
    position[1] = view.at.y;
    position[2] = view.at.z;
    angles[0] = view.angles.x;
    angles[1] = view.angles.y;
    angles[2] = view.angles.z;
    return true;
}

void expect_door_scene(uint8_t* rdram, uint32_t picture) {
    g_expected = {picture, current_kazooie_map(rdram)};
}

bool start_door_scene(uint8_t* rdram, uint32_t picture, bool& leaves_room) {
    leaves_room = false;
    g_expected = {};
    const Scene* const scene = scene_of(picture);
    if (scene == nullptr || g_state.step != Step::Off || door_shown(picture) ||
        save().flag(door_open_flag(picture))) {
        return false;
    }
    if (g_views.find({scene->map, scene->cuts[0].view}) == g_views.end()) {
        std::fprintf(stderr, "[kazooie] no view of the door of picture %u\n", picture);
        return false;
    }
    save().set_flag(kProgressFlags + scene->seen_flag, true);
    g_state = {};
    g_state.scene = scene;
    g_state.home = static_cast<uint8_t>(current_kazooie_map(rdram));
    leaves_room = g_state.home != scene->map;
    next(leaves_room ? Step::Going : Step::Showing);
    return true;
}

void start_switch_scene(uint8_t* rdram, uint32_t progress_flag) {
    const auto found =
        std::find_if(kSwitchScenes.begin(), kSwitchScenes.end(),
                     [&](const SwitchScene& s) { return s.flag == progress_flag; });
    if (found == kSwitchScenes.end() || g_state.step != Step::Off) return;
    const Scene& scene = found->scene;
    if (g_views.find({scene.map, scene.cuts[0].view}) == g_views.end()) {
        std::fprintf(stderr, "[kazooie] no view for the switch with flag 0x%X\n",
                     progress_flag);
        return;
    }
    g_state = {};
    g_state.scene = &scene;
    g_state.home = static_cast<uint8_t>(current_kazooie_map(rdram));
    next(Step::Waiting);
}

bool switch_scene_waits() {
    if (g_state.scene == nullptr || g_state.scene->picture != kNoPicture) return false;
    return g_state.step == Step::Waiting || g_state.step == Step::Going ||
           (g_state.step == Step::Showing && g_state.seconds < jiggy_time());
}

bool switch_scene_shows() {
    return g_state.step == Step::Showing && g_state.scene != nullptr &&
           g_state.scene->picture == kNoPicture;
}

bool scene_keeps_level() {
    return g_state.step != Step::Off && g_state.scene != nullptr &&
           g_state.scene->picture == kNoPicture;
}

uint32_t objects_used(uint8_t* rdram) { // of 200
    uint32_t objects = 0;
    for (uint32_t i = 0; i < 25; i++) {
        objects += static_cast<uint32_t>(std::popcount(static_cast<uint32_t>(
            MEM_BU(i, static_cast<gpr>(static_cast<int32_t>(0x80135450))))));
    }
    return objects;
}

// KT_TOUR=1, for testing, enters every world and stays a few seconds in each.
void test_tour(uint8_t* rdram, recomp_context* ctx) {
    static const bool wanted = std::getenv("KT_TOUR") != nullptr;
    if (!wanted) return;
    struct Stop {
        uint8_t map;
        uint8_t entrance;
    };
    constexpr std::array kStops = {
        Stop{0x02, 0x05}, Stop{0x07, 0x04}, Stop{0x0B, 0x05}, Stop{0x0D, 0x02},
        Stop{0x27, 0x01}, Stop{0x12, 0x08}, Stop{0x40, 0x07}, Stop{0x31, 0x10},
        Stop{0x1B, 0x14}, Stop{0x69, 0x01}};
    static size_t stop = 0;
    static float waited = 0.0F;
    static bool asked = false;
    if (stop == kStops.size()) return;
    Game game(rdram, ctx);
    waited += std::min(game.seconds(), 0.1F);
    if (!asked && waited > 6.0F) {
        asked = true;
        waited = 0.0F;
        std::fprintf(stderr, "[kazooie] tour: going to map 0x%X\n", kStops[stop].map);
        go_to_map(game, kStops[stop].map, kStops[stop].entrance);
    } else if (asked && waited > 6.0F && current_kazooie_map(rdram) == kStops[stop].map) {
        std::fprintf(stderr, "[kazooie] tour: map 0x%X runs, %u of 200 objects\n",
                     kStops[stop].map, objects_used(rdram));
        asked = false;
        stop++;
        if (stop == kStops.size()) std::fprintf(stderr, "[kazooie] tour: done\n");
    }
}

// KT_MOUNTAIN_TEST=1 brings Chimpy his orange, then presses the witch switch, and
// logs what comes of it.
void test_mountain(uint8_t* rdram, recomp_context* ctx) {
    static const bool wanted = std::getenv("KT_MOUNTAIN_TEST") != nullptr;
    if (!wanted) return;
    constexpr uint8_t kMountain = 0x02;
    constexpr uint32_t kFirstActor = 0x801067C4;
    constexpr uint32_t kNextActor = 0x8010682C;
    constexpr uint32_t kHeldMarker = 0x8008FDEC;
    constexpr uint32_t kSwitchFlag = 0x18;
    static int part = 0;
    static float waited = 0.0F;
    static float logged = 0.0F;
    StackRoom room(ctx);
    Game game(rdram, ctx);
    const float seconds = std::min(game.seconds(), 0.1F);
    waited += seconds;
    const uint32_t here = current_kazooie_map(rdram);
    const auto go_on = [&] {
        part++;
        waited = 0.0F;
    };
    if (part > 1 && part < 5 && (logged += seconds) > 0.5F) {
        logged = 0.0F;
        game.call(kHeldMarker);
        const bool held = game.result() != 0;
        const Vector at = player_position(game, rdram);
        std::fprintf(stderr,
                     "[kazooie] mountain test %d: map 0x%X at %.0f, %.0f, %.0f, in "
                     "pack %d, in hands %d, given %d, scene %d at %.1f, text 0x%X\n",
                     part, here, at.x, at.y, at.z,
                     save().flag(kLevelFlags + mm::kOrangeCarried) ? 1 : 0, held ? 1 : 0,
                     save().flag(kLevelFlags + mm::kOrangeReturned) ? 1 : 0,
                     static_cast<int>(g_state.step), g_state.seconds,
                     static_cast<uint32_t>(current_conversation(game)));
        const int32_t text = current_conversation(game);
        if (text > 0) close_conversation(game, static_cast<uint32_t>(text));
    }
    switch (part) {
        case 0:
            if (waited < 8.0F) break;
            go_to_map(game, kMountain, 5);
            go_on();
            break;
        case 1: {
            if (here != kMountain || waited < 8.0F) break;
            save().set_flag(kLevelFlags + mm::kOrangeCarried, true);
            game.call(kFirstActor, room.vector(0));
            for (gpr other = game.result(); other != 0; other = game.result()) {
                if (actor_id(rdram, other) == kActorBase + mm::kChimpy) {
                    Vector to = position(rdram, other);
                    to.x += 600.0F;
                    to.y += 100.0F;
                    move_player(rdram, to);
                    break;
                }
                game.call(kNextActor, room.vector(0));
            }
            go_on();
            break;
        }
        case 2: { // seen holding it, then nearer
            if (waited < 5.0F) break;
            game.call(kFirstActor, room.vector(0));
            for (gpr other = game.result(); other != 0; other = game.result()) {
                if (actor_id(rdram, other) == kActorBase + mm::kChimpy) {
                    Vector to = position(rdram, other);
                    to.x += 250.0F;
                    to.y += 60.0F;
                    move_player(rdram, to);
                    break;
                }
                game.call(kNextActor, room.vector(0));
            }
            go_on();
            break;
        }
        case 3:
            if (waited < 14.0F) break;
            save().set_flag(kProgressFlags + kSwitchFlag, true);
            start_switch_scene(rdram, kSwitchFlag);
            go_on();
            break;
        case 4:
            if (waited < 22.0F) break;
            std::fprintf(stderr, "[kazooie] mountain test: done\n");
            go_to_map(game, 0x07, 4); // Treasure Trove Cove
            go_on();
            break;
        case 5: // by the lighthouse
            if (here != 0x07 || waited < 6.0F) break;
            move_player(rdram, {1500.0F, 7000.0F, -3400.0F});
            go_on();
            break;
        case 6: {
            if (waited < 4.0F) break;
            const Vector at = player_position(game, rdram);
            std::fprintf(stderr, "[kazooie] mountain test: Cove at %.0f, %.0f, %.0f, "
                                 "%u of 200 objects\n", at.x, at.y, at.z,
                         objects_used(rdram));
            go_on();
            break;
        }
        default: break;
    }
}

// For testing, with KT_ALL_JIGGIES=1. KT_SCENE_TEST=2 finishes that picture by
// itself, runs its scene there and back, goes to a world and back, and logs what
// is remembered. It saves to the first file. KT_SCENE_LOAD=2 loads that file, for
// the next time the game is started.
void test_progress(uint8_t* rdram, recomp_context* ctx) {
    test_tour(rdram, ctx);
    test_mountain(rdram, ctx);
    static const char* const scene = std::getenv("KT_SCENE_TEST");
    static const char* const load = std::getenv("KT_SCENE_LOAD");
    if (scene == nullptr && load == nullptr) return;
    Game game(rdram, ctx);
    constexpr uint32_t kReadFiles = 0x80088518; // as the file menu does
    constexpr uint32_t kFilesRead = 0x80088520;
    constexpr uint32_t kUseFile = 0x800D37C0;   // for loading and saving
    constexpr uint32_t kFileToLoad = 0x8012B3F0;
    constexpr uint32_t kStartGame = 0x800A791C; // loads the file
    constexpr uint8_t kLobby = 0x69;
    constexpr uint8_t kCove = 0x07;
    enum class Test { Start, Scene, World, Back, Loading, Over };
    static Test test = Test::Start;
    static float waited = 0.0F;
    const uint32_t here = current_kazooie_map(rdram);
    const auto picture =
        static_cast<uint32_t>(std::atoi(scene != nullptr ? scene : load));
    const auto next_test = [&](Test to, const char* done) {
        std::fprintf(stderr, "[kazooie] scene test, %s: map 0x%X, placed %u, open %d\n",
                     done, here, jiggies_placed(save(), picture),
                     world_open(save(), picture) ? 1 : 0);
        test = to;
        waited = 0.0F;
    };
    waited += std::min(game.seconds(), 0.1F);
    // Nobody is there to press a button.
    static float quiet = 0.0F;
    if ((quiet += std::min(game.seconds(), 0.1F)) > 3.0F && test != Test::Over) {
        quiet = 0.0F;
        const int32_t text = current_conversation(game);
        const uint32_t objects = objects_used(rdram);
        std::fprintf(stderr, "[kazooie] scene test: map 0x%X, scene step %d at %.1f, "
                             "%u views drawn, talking %d, text 0x%X, %u of 200 objects\n",
                     here, static_cast<int>(g_state.step), g_state.seconds,
                     g_views_drawn, talking(game) ? 1 : 0, static_cast<uint32_t>(text),
                     objects);
        if (text > 0) close_conversation(game, static_cast<uint32_t>(text));
    }
    bool leaves_room = false;
    switch (test) {
        case Test::Start:
            if (waited < 8.0F) break;
            game.call(kReadFiles);
            game.call(kFilesRead);
            if (scene == nullptr) {
                // Only to load: kUseFile would save over the file first.
                MEM_B(0, static_cast<int32_t>(kFileToLoad)) = 0;
                next_test(Test::Loading, "before loading");
                game.call(kStartGame, tooie_map(kLobby), 1, 1);
                break;
            }
            game.call(kUseFile, 0);
            place_jiggies(save(), picture, picture_cost(picture));
            next_test(Test::Scene, "finished");
            if (!start_door_scene(rdram, picture, leaves_room)) {
                next_test(Test::Over, "NO SCENE");
            } else if (picture == 2) {
                g_state.home = 0x6B; // where its podium is
            }
            break;
        case Test::Scene:
            // Then as long as a player would take to walk anywhere.
            if (g_state.step != Step::Off) waited = 0.0F;
            if (waited < 6.0F) break;
            next_test(Test::World, "after the scene");
            if (start_door_scene(rdram, picture, leaves_room)) {
                next_test(Test::Over, "PLAYS AGAIN");
                break;
            }
            go_to_map(game, kCove, 4);
            break;
        case Test::World:
            if (here != kCove || waited < 8.0F) break;
            next_test(Test::Back, "in a world");
            go_to_map(game, kLobby, 1);
            break;
        case Test::Back:
            if (here == kLobby && waited >= 8.0F) next_test(Test::Over, "back again");
            break;
        case Test::Loading:
            if (here == kLobby && waited >= 8.0F) next_test(Test::Over, "loaded");
            break;
        case Test::Over: break;
    }
}

bool door_shown(uint32_t picture) {
    const Scene* const scene = scene_of(picture);
    return scene != nullptr && save().flag(kProgressFlags + scene->seen_flag);
}

bool door_scene_on(uint32_t picture) {
    if (g_expected.picture == picture) return true;
    return (g_state.step == Step::Going || g_state.step == Step::Showing) &&
           g_state.scene->picture == picture;
}

bool door_scene_running() {
    return g_state.step != Step::Off && g_state.step != Step::Waiting;
}

bool door_scene_opens(uint32_t picture) {
    return g_state.step == Step::Showing && g_state.scene->picture == picture &&
           g_state.seconds >= g_state.scene->opens_at;
}

void update_door_scene(uint8_t* rdram, recomp_context* ctx, gpr position,
                       gpr angles) {
    if (g_expected.picture != 0 && current_kazooie_map(rdram) != g_expected.map) {
        g_expected = {};
    }
    if (g_state.step == Step::Off) return;
    Game game(rdram, ctx);
    const uint32_t here = current_kazooie_map(rdram);
    g_state.seconds += std::min(game.seconds(), 0.1F);

    switch (g_state.step) {
        case Step::Waiting:
            if (here != g_state.home) {
                next(Step::Off); // the player has left already
            } else if (g_state.seconds >= kSwitchDelay && !talking(game)) {
                next(here == g_state.scene->map ? Step::Showing : Step::Going);
            }
            return;
        case Step::Going:
            if (arrive(game, here, g_state.scene->map, kDoorRoomEntrance)) {
                next(Step::Showing);
            }
            break;
        case Step::Returning:
            if (arrive(game, here, g_state.home, g_state.scene->back_to)) {
                // Another room's player: not held, and seen.
                g_state.holding = false;
                g_state.hidden = false;
                next(Step::Off);
            }
            break;
        default: break;
    }
    const bool away = g_state.home != g_state.scene->map;
    if (g_state.step == Step::Going || g_state.step == Step::Returning) {
        if (g_state.seconds > kGivesUpAfter) {
            if (here == g_state.scene->map) {
                hold(game, false);
                hide_player(game, rdram, false);
            }
            next(Step::Off);
            return;
        }
        // The last view stays until the screen has gone dark.
        if (g_state.step == Step::Going || here != g_state.scene->map) return;
        g_state.last_view = true;
    }
    if (g_state.step != Step::Showing && g_state.step != Step::Returning) return;

    if (here != g_state.scene->map) { // taken away by something else
        g_state.holding = false;
        next(Step::Off);
        return;
    }
    hold(game, true);
    if (away) hide_player(game, rdram, true);
    if (g_state.step == Step::Showing && g_state.seconds >= g_state.scene->ends_at) {
        if (!away) {
            hold(game, false);
            next(Step::Off);
            return;
        }
        next(Step::Returning);
        g_state.last_view = true;
    }
    const View* const view = view_now();
    if (view == nullptr) return;
    Vector at = view->at;
    for (const SwitchScene& shown : kSwitchScenes) {
        if (&shown.scene != g_state.scene) continue;
        constexpr float kRadians = std::numbers::pi_v<float> / 180.0F;
        const float pitch = view->angles.x * kRadians;
        const float yaw = view->angles.y * kRadians;
        at.x -= std::sin(yaw) * std::cos(pitch) * shown.forward;
        at.y += std::sin(pitch) * shown.forward;
        at.z -= std::cos(yaw) * std::cos(pitch) * shown.forward;
    }
    const auto put = [&](gpr at, const Vector& value) {
        write_float(rdram, at, value.x);
        write_float(rdram, at + 4, value.y);
        write_float(rdram, at + 8, value.z);
    };
    put(position, at);
    put(angles, view->angles);
}

} // namespace tooie::kazooie

extern "C" void tooie_kz_view(uint8_t* rdram, recomp_context* ctx) {
    const gpr position = ctx->r5;
    const gpr angles = ctx->r6;
    tooie::kazooie::g_views_drawn++;
    tooie::kazooie::update_lair_water(rdram, ctx);
    tooie::kazooie::update_cove_water(rdram, ctx, position, angles);
    tooie::kazooie::update_door_scene(rdram, ctx, position, angles);
    tooie::kazooie::update_cheato_scene(rdram, position, angles);
    tooie::kazooie::update_switch_jiggies(rdram, ctx);
    tooie::kazooie::update_moved_honeycombs(rdram, ctx);
    if (tooie::kazooie::player_in_room(rdram)) {
        tooie::kazooie::update_scenes(rdram, ctx, position, angles);
    }
}
