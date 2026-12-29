#ifndef __TOOIE_KAZOOIE_GAME_CALL_HPP__
#define __TOOIE_KAZOOIE_GAME_CALL_HPP__

#include <bit>
#include <cstdint>

#include "recomp.h"

// Shared by Kazooie's objects: calling Tooie's own functions, and the parts of
// Tooie's object record that they use. All of it was read from Tooie's code.
namespace tooie::kazooie {

// Calls Tooie's functions from inside one of ours. The game expects its
// registers back as they were, so everything is put back when this goes away:
// set a result in ctx->r2 only after that.
class Game {
public:
    Game(uint8_t* rdram, recomp_context* ctx);
    ~Game() { *ctx_ = saved_; }
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    // Runs the function at `address`. Its result is in r2, or f0 for a float.
    void call(uint32_t address, gpr a0 = 0, gpr a1 = 0, gpr a2 = 0, gpr a3 = 0);

    // Three floats of the game's memory, there as long as this object is.
    gpr vector() const { return stack_ + 0x40; }
    void set_vector(float x, float y, float z);
    // Room for one more float.
    gpr spare() const { return stack_ + 0x4C; }
    void set_argument(uint32_t index, float value); // the fifth is 4

    bool chance(float odds);      // true that part of the time, from 0 to 1
    float random(float low, float high);
    float seconds();              // since the last game frame
    // Has the game call `function` with `argument` after that long.
    void call_later(float seconds, uint32_t function, gpr argument = 0);

    void player_position(gpr out); // the current player's; three floats

    int32_t result() const { return static_cast<int32_t>(ctx_->r2); }
    float float_result() const { return ctx_->f0.fl; }

private:
    uint8_t* rdram_;
    recomp_context* ctx_;
    recomp_context saved_;
    gpr stack_;
};

// Whether somebody is playing in this room. Tooie has a record of the player in a
// room without an entrance too, but one that is doing nothing.
bool player_in_room(uint8_t* rdram);

// Tooie's object record.
namespace actor {
constexpr uint32_t kMarker = 0x00;
constexpr uint32_t kPosition = 0x04;
constexpr uint32_t kNumber = 0x1C; // ours: which one of its kind it is
constexpr uint32_t kStep = 0x20;   // ours
constexpr uint32_t kScale = 0x38;
constexpr uint32_t kYaw = 0x48;
constexpr uint32_t kYawTarget = 0x54;
constexpr uint32_t kTimer = 0x58; // ours
} // namespace actor

// Message sent to an object that a player touches; the argument is the
// player's marker.
constexpr uint32_t kTouched = 0x3E;

inline float read_float(uint8_t* rdram, gpr at) {
    return std::bit_cast<float>(MEM_W(0, at));
}
inline void write_float(uint8_t* rdram, gpr at, float value) {
    MEM_W(0, at) = std::bit_cast<int32_t>(value);
}

void remove_actor(Game& game, gpr actor);

// Whether the player whose marker this is may pick something up now.
bool may_collect(Game& game, uint8_t* rdram, gpr player_marker);

// Shows one picture of a sprite object.
void show_frame(uint8_t* rdram, gpr actor, uint32_t frame, bool mirrored);

// The Kazooie map being played, or 0 in one of Tooie's.
uint32_t current_kazooie_map(uint8_t* rdram);

// Tooie's particles.
constexpr uint32_t kSparkleHoneycomb = 0;
constexpr uint32_t kSparkleNote = 5;
void sparkle(Game& game, gpr position, uint32_t kind);
void play_music(Game& game, uint32_t track);
// Heard in full up to `near`, and not at all from `far`.
void play_sound_at(Game& game, uint32_t sound, float pitch, uint32_t volume,
                   gpr position, float near, float far);

} // namespace tooie::kazooie

#endif
