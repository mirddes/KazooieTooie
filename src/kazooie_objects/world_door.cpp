#include <algorithm>
#include <array>

#include "../kazooie_audio.hpp"
#include "door_scene.hpp"
#include "lair.hpp"
#include "lair_game.hpp"
#include "lair_progress.hpp"

// The doors of the worlds, which open when their picture is complete. From
// func_80388524 in src/lair/lairspawnqueue.c in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0).
//
// The scene in door_scene.cpp shows the door open as soon as the picture is
// complete. If it could not be shown, or the picture was completed before there
// were scenes, the door opens when the player walks up to it.
namespace tooie::kazooie {
namespace {

constexpr uint16_t kFinalDoor = 0x2E5;
constexpr uint32_t kSetState = 0x80102424; // and start its animation
constexpr uint32_t kStopBlocking = 0x8010A624;
enum State : int32_t { kStandsShut = 1, kSwingsOpen, kStandsOpen };

enum class Moves { Yaw, Pitch, Up, SlideLeft, SlideRight, Animation };
struct WorldDoor {
    uint16_t id;
    uint8_t picture;
    Moves moves;
    float speed; // a frame
    float end;   // an angle, how far it goes, or frames
    uint16_t start_sound;
    float pitch;
    uint16_t end_sound; // 0 for none
};
constexpr std::array kDoors = {
    WorldDoor{0x20E, 1, Moves::Yaw, 1.4F, 270.0F,
              0x6B, 0.6F, 0x6C},
    WorldDoor{0x211, 2, Moves::Pitch, 1.4F, 90.0F,
              0x6B, 0.6F, 0x6C},
    WorldDoor{0x212, 3, Moves::Up, 5.0F, 365.0F,
              0x9A, 0.5F, 0x7F},
    WorldDoor{0x210, 4, Moves::Yaw, 1.4F, 90.0F,
              0x6B, 0.6F, 0x6C},
    WorldDoor{0x235, 5, Moves::SlideLeft, 3.6F, 250.0F,
              0x18, 0.5F, 0},
    WorldDoor{0x236, 5, Moves::SlideRight, 3.6F, 250.0F,
              0x18, 0.5F, 0},
    WorldDoor{0x226, 6, Moves::Up, 5.0F, 300.0F,
              0x3EC, 0.8F, 0x6C},
    WorldDoor{0x228, 7, Moves::Yaw, 1.4F, 90.0F,
              0x6B, 0.6F, 0x6C},
    WorldDoor{0x20F, 8, Moves::Up, 5.0F, 290.0F,
              0x9A, 0.5F, 0x7F},
    WorldDoor{0x234, 9, Moves::Up, 3.2F, 270.0F,
              0x3EC, 0.8F, 0x6C},
    WorldDoor{kFinalDoor, kFinalDoorPicture, Moves::Animation, 1.0F, 90.0F,
              0x6B, 0.4F, 0x6C},
};

constexpr float kSlideWidth = 252.0F; // of each of the two doors

// Ours, in the object's own space.
constexpr uint32_t kMoved = 0x20; // f32
constexpr uint32_t kStartY = 0x24; // f32

enum Step : int32_t { kShut = 0, kOpening, kOpen };
constexpr uint32_t kDoorStep = 0x28;

constexpr float kWalkedUpTo = 900.0F;

const WorldDoor& door_of(uint8_t* rdram, gpr actor) {
    const uint32_t id = (MEM_W(0x6C, actor) >> 9 & 0xFFF) - kActorBase;
    for (const WorldDoor& door : kDoors) {
        if (door.id == id) return door;
    }
    return kDoors[0]; // never: only these are registered
}

struct Centre {
    Vector at;
    float yaw = 0.0F;
    bool known = false;
} g_centre;

void place_slide(uint8_t* rdram, gpr actor, const WorldDoor& door, float moved) {
    if (!g_centre.known) return;
    const float side = door.moves == Moves::SlideLeft ? -1.0F : 1.0F;
    const Vector out =
        turn({(kSlideWidth + moved) * side, 0.0F, 0.0F}, g_centre.yaw);
    set_yaw(rdram, actor, g_centre.yaw);
    set_position(rdram, actor,
                 {g_centre.at.x + out.x, position(rdram, actor).y,
                  g_centre.at.z + out.z});
}

bool turns(const WorldDoor& door) {
    return door.moves == Moves::Yaw || door.moves == Moves::Pitch;
}
bool goes_away(const WorldDoor& door) {
    return !turns(door) && door.moves != Moves::Animation;
}

void set_angle(uint8_t* rdram, gpr actor, const WorldDoor& door, float angle) {
    if (door.moves == Moves::Yaw) {
        set_yaw(rdram, actor, angle);
    } else {
        write_float(rdram, actor + actor::kPitch, angle);
    }
}

void init(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    const WorldDoor& door = door_of(rdram, actor);
    write_float(rdram, actor + kStartY, position(rdram, actor).y);
    // Shown already, but the player left before it had finished.
    if (door_shown(door.picture) && !door_scene_on(door.picture)) {
        save().set_flag(door_open_flag(door.picture), true);
    }
    if (!world_open(save(), door.picture)) {
        if (door.moves == Moves::SlideLeft || door.moves == Moves::SlideRight) {
            place_slide(rdram, actor, door, 0.0F);
        }
        return;
    }
    MEM_W(kDoorStep, actor) = kOpen;
    Game game(rdram, ctx);
    if (goes_away(door)) {
        remove_actor(game, actor);
    } else if (turns(door)) {
        set_angle(rdram, actor, door, door.end);
    } else {
        game.call(kSetState, actor, kStandsOpen);
        game.call(kStopBlocking, actor);
    }
}

// Moves the door on by `step`. True once it is all the way open.
bool move(Game& game, uint8_t* rdram, gpr actor, const WorldDoor& door,
          float step) {
    if (turns(door)) {
        const float angle =
            step + (door.moves == Moves::Yaw
                        ? yaw(rdram, actor)
                        : read_float(rdram, actor + actor::kPitch));
        set_angle(rdram, actor, door, std::min(angle, door.end));
        return angle >= door.end;
    }
    const float moved = read_float(rdram, actor + kMoved) + step;
    write_float(rdram, actor + kMoved, moved);
    if (door.moves == Moves::Up) {
        Vector at = position(rdram, actor);
        at.y = read_float(rdram, actor + kStartY) + moved;
        set_position(rdram, actor, at);
    } else if (door.moves == Moves::Animation) {
        if (moved >= door.end) game.call(kSetState, actor, kStandsOpen);
    } else {
        place_slide(rdram, actor, door, moved);
    }
    return moved >= door.end;
}

bool should_open(Game& game, uint8_t* rdram, gpr actor, uint32_t picture) {
    if (door_scene_on(picture)) return door_scene_opens(picture);
    if (!picture_complete(save(), picture)) return false;
    const Vector player = player_position(game, rdram);
    return distance(player, position(rdram, actor)) < kWalkedUpTo;
}

void update(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    const WorldDoor& door = door_of(rdram, actor);
    if (MEM_W(kDoorStep, actor) == kOpen) return;
    Game game(rdram, ctx);
    if (MEM_W(kDoorStep, actor) == kShut) {
        if (!should_open(game, rdram, actor, door.picture)) return;
        MEM_W(kDoorStep, actor) = kOpening;
        lair_sound_everywhere(game, rdram, door.start_sound, door.pitch);
        if (door.moves == Moves::SlideLeft) play_tune(0x64);
        if (door.moves == Moves::Animation) {
            game.call(kSetState, actor, kSwingsOpen);
        }
    }
    if (!move(game, rdram, actor, door, door.speed * kFrames * game.seconds())) {
        return;
    }
    MEM_W(kDoorStep, actor) = kOpen;
    save().set_flag(door_open_flag(door.picture), true);
    if (door.end_sound != 0) {
        lair_sound_everywhere(game, rdram, door.end_sound, 1.0F);
    }
    if (goes_away(door)) {
        remove_actor(game, actor);
    } else if (door.moves == Moves::Animation) {
        game.call(kStopBlocking, actor);
    }
}

} // namespace

void set_sliding_door_centre(const Record& marker) {
    g_centre.at = {static_cast<float>(marker.position[0]),
                   static_cast<float>(marker.position[1]),
                   static_cast<float>(marker.position[2])};
    g_centre.yaw = marker.yaw;
    g_centre.known = true;
}

void register_world_door(uint16_t kazooie_id, uint16_t model,
                         uint16_t animation) {
    ActorDef def;
    def.kazooie_id = kazooie_id;
    def.marker = kDoorMarker;
    def.model = model;
    def.init = init;
    def.update = update;
    def.draw = kDrawSolid;
    def.flags_24 = kSolid;
    def.flags_3c = kDoorFlags3c;
    if (animation != 0) {
        constexpr float kStill = 1.0e8F;
        constexpr uint16_t kOnceFromStart = 0x42;
        constexpr uint16_t kOnceFromEnd = 0x82;
        def.animations = {{},
                          {kStill, animation, kOnceFromStart},
                          {3.0F, animation, kOnceFromStart},
                          {kStill, animation, kOnceFromEnd}};
    }
    register_actor(def);
}

} // namespace tooie::kazooie
