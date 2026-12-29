#include "kazooie_scenes.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>

#include "kazooie_enemies/port/bridge.h"
#include "kazooie_enemies/port/eyrie_state.h"
#include "kazooie_import.hpp"
#include "kazooie_objects/door_scene.hpp"
#include "kazooie_objects/lair_game.hpp"
#include "kazooie_objects/still_view_walls.hpp"
#include "kazooie_objects/tooies_mountain.hpp"
#include "kazooie_save.hpp"
#include "kazooie_title.hpp"

namespace tooie::cutscene_skip {
bool hold_enabled(); // cutscene_skip.cpp: Start is held to skip, and not pressed
}

namespace tooie::kazooie {
namespace {

constexpr uint32_t kSpiralMountainMap = 0x01; // Kazooie's
constexpr uint32_t kCurrentMap = 0x80132DC2;
constexpr uint32_t kRoomPending = 0x80127642; // nonzero while leaving for another
constexpr uint32_t kStartHeldFrames = 0x80079A14;
constexpr uint32_t kPlayers = 0x80135490;
constexpr uint32_t kCurrentPlayer = 0x800F54E4;
constexpr uint32_t kSetVisible = 0x800A3544; // (player record, whether)

// Kazooie's opening can only be skipped once a file has been used. Here it always
// can, and with it all that is left of the opening.
// Its title goes to the choice of a file, with a press even where Start has to be held.
enum class Skip { Never, Always, ToFiles };

// From cutscenetrigger_update in src/core2/code_956B0.c of the Banjo-Kazooie
// decompilation (github.com/n64decomp/banjo-kazooie, CC0): the flag that a scene
// sets when it is over, and where the player goes then.
struct Scene {
    uint8_t map;
    uint8_t over_flag;
    uint8_t next_map = 0;
    uint8_t next_entrance = 0;
    Skip skip = Skip::Never; // with Start, to skip_map
    uint8_t skip_map = 0;
    uint8_t skip_entrance = 0;
    // It moves on after this long whatever happens: half as long again as it takes.
    float longest = 180.0F; // seconds
};
constexpr uint8_t kMountain = 0x01;
constexpr uint8_t kFromHouse = 0x12;
constexpr uint8_t kLobby = 0x69;
// The lair's door opens from 4 to 5.5 seconds. Kazooie's music ends the scene at 6.6,
// but here it may be some seconds behind.
constexpr float kDoorScene = 6.6F;
// Kazooie ends the scenes of its title with a door that something unseen reaches after
// this long.
constexpr float kLogosLength = 13.2F;
constexpr float kConcertLength = 72.5F;
// The game's name is shown over the start of the concert, before anybody is in view.
// Kazooie shows it over the start of what follows, which here has the logo already.
constexpr float kNameShown = 6.0F;
constexpr std::array kScenes = {
    Scene{0x85, 0, 0x7B, 0, Skip::Always, kMountain, kFromHouse, 20.0F},
    Scene{0x7B, 1, 0x81, 0, Skip::Always, kMountain, kFromHouse, 110.0F},
    Scene{0x81, 0, 0x7D, 0, Skip::Always, kMountain, kFromHouse, kDoorScene},
    Scene{0x7D, 0, 0x7C, 0, Skip::Always, kMountain, kFromHouse, 55.0F},
    Scene{0x7C, 0, 0x86, 0, Skip::Always, kMountain, kFromHouse, 45.0F},
    Scene{0x86, 0, 0x89, 0, Skip::Always, kMountain, kFromHouse, 50.0F},
    Scene{0x89, 0, kMountain, kFromHouse, Skip::Always, kMountain, kFromHouse, 55.0F},
    Scene{0x82, 0, kLobby, 0x12, Skip::Always, kLobby, 0x12},
    Scene{.map = kLogosMap, .over_flag = 0, .next_map = kConcertMap, .skip = Skip::ToFiles,
          .longest = kLogosLength},
    Scene{.map = kConcertMap, .over_flag = 0, .skip = Skip::ToFiles,
          .longest = kConcertLength},
};

// Some scenes may never set their flag here, if what sets it isn't ported. They
// are over this long after their camera has stopped.
constexpr float kAfterCamera = 1.0F;

struct State {
    uint32_t map = 0; // Tooie's number
    bool leaving = false;
    bool skip = false; // asked for
    bool holding = false;
    bool hidden = false;
    int still = -1; // the still camera that `at` was found for
    bool had_view = false;
    float seconds = 0.0F;
    float without_view = 0.0F;
    uint32_t start_held = 1; // the press that opened the file doesn't count
    Vector at;               // the last view
    Vector angles;
    Vector player;
} g_state;

const Scene* scene_of(uint32_t kazooie_map) {
    const auto found = std::ranges::find(kScenes, kazooie_map, &Scene::map);
    return found == kScenes.end() ? nullptr : &*found;
}

// Tooie only works its camera out for a player. In a room without one its own
// record of it, a position and angles, is written to.
constexpr uint32_t kCamera = 0x8012D500;     // where the record is
constexpr uint32_t kCameraAngles = 0x18;     // in it
constexpr uint32_t kCameraMoved = 0x800CAF34; // works out what is seen from it

constexpr uint32_t kHeldLong = 30; // frames

gpr address(uint32_t vram) { return static_cast<int32_t>(vram); }

gpr player_record(Game& game, uint8_t* rdram) {
    game.call(kCurrentPlayer);
    return MEM_W(0, address(kPlayers + game.result() * 4));
}

bool start_pressed(uint8_t* rdram) {
    const auto held = static_cast<uint32_t>(MEM_W(0, address(kStartHeldFrames)));
    const bool pressed = held != 0 && g_state.start_held == 0;
    g_state.start_held = held;
    if (title_on(rdram)) return pressed || g_state.skip;
    if (cutscene_skip::hold_enabled()) return g_state.skip;
    return pressed || held > kHeldLong; // which may have begun in the room before
}

void hold(Game& game, bool wanted) {
    if (wanted == g_state.holding) return;
    g_state.holding = wanted;
    if (wanted) hold_player(game);
    else release_player(game);
}

void leave(Game& game, uint32_t map, uint32_t entrance, const char* why) {
    std::fprintf(stderr, "[kazooie] cutscene 0x%02X %s after %.1f s\n",
                 kazooie_map(g_state.map), why, g_state.seconds);
    g_state.leaving = true;
    go_to_map(game, static_cast<uint8_t>(map), entrance);
}

} // namespace

bool cutscene_map(uint8_t* rdram) {
    return scene_of(current_kazooie_map(rdram)) != nullptr;
}

void skip_scene() { g_state.skip = true; }

bool scene_running(uint8_t* rdram) {
    if (cutscene_map(rdram)) return false;
    std::array<float, 3> at{};
    std::array<float, 3> angles{};
    return kz_camera(at.data(), angles.data()) != 0 || door_scene_running();
}

void update_scenes(uint8_t* rdram, recomp_context* ctx, gpr position, gpr angles) {
    const uint32_t map = MEM_HU(0, address(kCurrentMap));
    if (map != g_state.map) {
        g_state = {}; // a player's hold ends with the map
        forget_title_sign();
        g_state.map = map;
    }
    uint32_t here = current_kazooie_map(rdram);
    // Bottles' lessons in Tooie's Spiral Mountain have the cameras of Kazooie's.
    const bool lesson = here == 0 && kz_still_camera() >= 0 && in_joined_mountain(rdram);
    if (lesson) here = kSpiralMountainMap;
    if (here == 0) {
        g_state.still = -1;
        return;
    }
    Game game(rdram, ctx);
    const Scene* const scene = scene_of(here);

    std::array<float, 3> at{};
    std::array<float, 3> turn{};
    // A script's still camera, unless a cutscene moves its own.
    const int still = kz_still_camera();
    const bool moving = kz_camera(at.data(), turn.data()) != 0;
    // Or one that it has put where no camera of the layout is.
    const bool placed = !moving && kz_placed_camera(at.data(), turn.data()) != 0;
    const bool view =
        moving || placed || (still >= 0 && still_view(here, static_cast<uint32_t>(still),
                                            at.data(), turn.data()));
    if (lesson && view) move_lesson_view(static_cast<uint32_t>(still), at.data());
    if (view) {
        g_state.had_view = true;
        g_state.without_view = 0.0F;
        const Vector turned{turn[0], turn[1], turn[2]};
        const bool in_play = scene == nullptr && !moving;
        if (!in_play || placed) {
            g_state.at = {at[0], at[1], at[2]};
        } else if (g_state.still != still) {
            // The eagle's cameras look at him, wherever the player stands.
            const Vector camera{at[0], at[1], at[2]};
            g_state.at = kz_eyrie_on_camera() != 0
                             ? camera
                             : clear_of_walls(rdram, ctx, camera, turned);
        }
        g_state.still = in_play && !placed ? still : -1;
        g_state.angles = turned;
    }
    if (!view) {
        static std::pair<uint32_t, int> missing;
        if (still >= 0 && missing != std::pair{here, still}) {
            missing = {here, still};
            std::fprintf(stderr, "[kazooie] map 0x%X has no still camera %d\n", here, still);
        }
        g_state.still = -1;
    }
    const bool present = player_in_room(rdram);
    if (scene == nullptr) {
        if (present) hold(game, moving); // whoever talks holds the player already
    } else {
        const float seconds = game.seconds();
        g_state.seconds += seconds;
        if (!view) g_state.without_view += seconds;
        if (present) {
            if (!g_state.hidden) {
                g_state.player = player_position(game, rdram);
                g_state.hidden = true;
            }
            hold(game, true);
            game.call(kSetVisible, player_record(game, rdram), 0);
            move_player(rdram, g_state.player); // there may be no floor
        }
        const bool start = start_pressed(rdram);
        if (!g_state.leaving && MEM_BU(0, address(kRoomPending)) == 0) {
            if (scene->skip == Skip::ToFiles) {
                const bool over = g_state.seconds > scene->longest;
                g_state.leaving = start || over;
                if (start) {
                    open_files_from_title(rdram, ctx);
                } else if (over && scene->next_map != 0) {
                    leave(game, scene->next_map, scene->next_entrance, "over");
                } else if (over) {
                    go_on_from_title(rdram, ctx);
                }
            } else if (start && scene->skip == Skip::Always) {
                leave(game, scene->skip_map, scene->skip_entrance, "skipped");
            } else if (kz_map_flag(scene->over_flag) != 0) {
                leave(game, scene->next_map, scene->next_entrance, "over");
            } else if ((g_state.had_view && g_state.without_view > kAfterCamera) ||
                       g_state.seconds > scene->longest) {
                leave(game, scene->next_map, scene->next_entrance, "ran out");
            }
        }
    }
    if (!view && (scene == nullptr || !g_state.had_view)) return;
    const auto put = [&](gpr to, const Vector& value) {
        write_float(rdram, to, value.x);
        write_float(rdram, to + 4, value.y);
        write_float(rdram, to + 8, value.z);
    };
    put(position, g_state.at);
    put(angles, g_state.angles);
    if (scene != nullptr && scene->map == kConcertMap && g_state.seconds < kNameShown) {
        show_title_sign(game, g_state.at, g_state.angles);
    } else {
        hide_title_sign();
    }
}

void update_empty_scene(uint8_t* rdram, recomp_context* ctx) {
    if (!cutscene_map(rdram) || player_in_room(rdram)) return;
    const gpr camera = MEM_W(0, address(kCamera));
    if (camera == 0) return;
    update_scenes(rdram, ctx, camera, camera + kCameraAngles);
    static const bool logged = std::getenv("KT_SCENE_LOG") != nullptr; // for tests
    static uint32_t frames = 0;
    if (logged && frames++ % 60 == 0) {
        std::fprintf(stderr, "[scene] 0x%02X at %.1f s, camera %s at %.0f, %.0f, %.0f\n",
                     current_kazooie_map(rdram), g_state.seconds,
                     g_state.without_view > 0.0F ? "still" : "moving", g_state.at.x,
                     g_state.at.y, g_state.at.z);
    }
    if (g_state.had_view) Game(rdram, ctx).call(kCameraMoved, camera);
}

} // namespace tooie::kazooie
