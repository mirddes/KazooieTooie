#include <cmath>
#include <cstdlib>

#include "../kazooie_dialog.hpp"
#include "lair.hpp"
#include "lair_game.hpp"
#include "lair_progress.hpp"

// The doors that open for a number of notes. From func_80387730 and
// func_80387DA8 in src/lair/lairspawnqueue.c in the Banjo-Kazooie decompilation
// (github.com/n64decomp/banjo-kazooie, CC0).
namespace tooie::kazooie {
namespace {

// Ours, in the object's own space.
constexpr uint32_t kGlow = 0x20;      // f32, 0 to 255: the note, then the number
constexpr uint32_t kGlowSpeed = 0x24; // f32
constexpr uint32_t kFade = 0x28;      // f32: how much of the door has gone
constexpr uint32_t kOpening = 0x2C;

constexpr uint32_t kNoteMesh = 0x1F2;
constexpr uint32_t kNumberMesh = 0x1F3;

constexpr uint32_t kLearned = 0x800C6E38; // (move)
constexpr uint32_t kNoteDoorLesson = 0x13; // as a move

constexpr float kGlowStep = 3.5F * kFrames; // a second
constexpr float kFadeStep = 7.0F * kFrames;
constexpr float kNear = 500.0F;    // shows the player's notes
constexpr float kWarn = 290.0F;    // says there are too few
constexpr float kReach = 140.0F;   // opens the door
constexpr float kWidth = 224.0F;   // the door's position is one edge of it
constexpr float kHeight = 205.0F;
constexpr uint32_t kTooFewNotes = 0xB0; // volatile flag
constexpr uint32_t kDoorSparkles = 4; // a frame

void init(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    write_float(rdram, actor + kGlowSpeed, kGlowStep);
    if (note_door_open(save(), lair_layout_number(rdram, actor))) {
        Game game(rdram, ctx);
        remove_actor(game, actor);
    }
}

void glow(uint8_t* rdram, gpr actor, float seconds) {
    float level = read_float(rdram, actor + kGlow) +
                  read_float(rdram, actor + kGlowSpeed) * seconds;
    if (level >= 255.0F) {
        level = 255.0F;
        write_float(rdram, actor + kGlowSpeed, -kGlowStep);
    } else if (level <= 0.0F) {
        level = 0.0F;
        write_float(rdram, actor + kGlowSpeed, kGlowStep);
    }
    write_float(rdram, actor + kGlow, level);
}

Vector on_door(uint8_t* rdram, gpr actor, float across, float up) {
    const float size = scale(rdram, actor);
    const Vector from = position(rdram, actor);
    const Vector to =
        turn({across * kWidth * size, 0.0F, 0.0F}, yaw(rdram, actor));
    return {from.x + to.x, from.y + up * kHeight * size, from.z + to.z};
}

void update(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    Game game(rdram, ctx);
    const float seconds = game.seconds();
    glow(rdram, actor, seconds);

    const uint32_t door = lair_layout_number(rdram, actor);
    if (MEM_W(kOpening, actor) == 0) {
        const Vector player = player_position(game, rdram);
        // KT_ALL_NOTES is for testing: the doors act as if every note was found.
        static const bool all_notes = std::getenv("KT_ALL_NOTES") != nullptr;
        const uint32_t notes = all_notes ? 900 : save().note_score();
        const float away = distance(player, position(rdram, actor));
        if (away < kNear) show_counter(game, rdram, kHudNotes, notes);
        // The doors wait for Bottles to explain them. Tooie's files begin with that.
        game.call(kLearned, kNoteDoorLesson);
        if (game.result() == 0) return;
        if (notes < note_door_cost(door)) {
            if (door >= 2 && away < kWarn) {
                say_once_this_session(game, rdram, kTooFewNotes);
            }
            return;
        }
        if (distance(player, on_door(rdram, actor, 0.5F, 0.0F)) >= kReach) return;
        MEM_W(kOpening, actor) = 1;
        hold_player(game);
    }

    const float fade =
        read_float(rdram, actor + kFade) + kFadeStep * seconds;
    write_float(rdram, actor + kFade, fade);
    set_opacity(rdram, actor, 255.0F - fade);
    if (fade < 255.0F) {
        if (!is_drawn(rdram, actor)) return;
        for (uint32_t i = 0; i < kDoorSparkles; i++) {
            const float across = game.random(0.0F, 1.0F);
            const float up = game.random(0.0F, 1.0F);
            twinkle(game, on_door(rdram, actor, across, up));
        }
        return;
    }
    open_note_door(save(), door);
    release_player(game);
    remove_actor(game, actor);
}

void draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr actor = ctx->r4;
    const gpr list = ctx->r5;
    Game game(rdram, ctx);
    const auto level =
        static_cast<uint32_t>(std::lround(read_float(rdram, actor + kGlow)));
    fade_mesh(game, mesh_effect(game, rdram, actor, kNoteMesh), level, level,
              0.0F);
    fade_mesh(game, mesh_effect(game, rdram, actor, kNumberMesh), 255 - level,
              255 - level, 0.0F);
    show_only_part(game, lair_layout_number(rdram, actor), kNoteDoors);
    game.call(kDrawSolid, actor, list);
}

} // namespace

void register_note_door(uint16_t model) {
    ActorDef def;
    def.kazooie_id = 0x203;
    def.marker = kDoorMarker;
    def.model = model;
    def.init = init;
    def.update = update;
    def.draw = draw;
    def.flags_24 = kSolid | kHasMeshEffects;
    def.flags_3c = kDoorFlags3c;
    register_actor(def);
}

} // namespace tooie::kazooie
