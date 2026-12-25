#ifndef __TOOIE_KAZOOIE_ACTORS_HPP__
#define __TOOIE_KAZOOIE_ACTORS_HPP__

#include <cstdint>
#include <vector>

#include "recomp.h"

// How an object ported from Kazooie becomes an object in Tooie.
//
// Tooie makes every object by asking for the "get info" function of an object
// id and reading the 0x48-byte record it returns. Ported objects answer the
// same question, so Tooie creates, updates, draws and frees them like its own.
//
// Each object lives in its own file in src/kazooie_objects/ and has one
// function that calls register_actor. Those functions are listed, one line
// each, where the ROM is loaded. Register everything before the game starts.
namespace tooie::kazooie {

// Tooie keeps an object's id in 12 bits; its own stop at 0x545.
constexpr uint32_t kActorBase = 0x800;
constexpr uint32_t kActorCount = 0x400; // Kazooie's stop at 0x3CB

// A function the game can call: one of Tooie's own, by address, or one written
// here. Only core1 and core2 functions and the fixed overlay entry points stay
// at one address; an overlay's own functions move.
class GameFunction {
public:
    GameFunction() = default;
    GameFunction(uint32_t tooie_address) : address_(tooie_address) {}
    GameFunction(recomp_func_t* function);
    uint32_t address() const { return address_; }

private:
    uint32_t address_ = 0;
};

// One entry for each state, from state 0. Asset 0 means no animation.
struct ActorAnimation {
    float seconds = 0.0F;
    uint16_t asset = 0;
    uint16_t flags = 0;
};

// Tooie's object record. The defaults are the values most of its objects use.
struct ActorDef {
    uint16_t kazooie_id = 0;
    // Tooie's marker decides how the player and other objects react to it.
    uint16_t marker = 0;
    uint16_t model = 0; // Tooie asset id; 0xFFFF for none
    uint16_t start_state = 1;
    std::vector<ActorAnimation> animations;
    GameFunction update;
    GameFunction update_second = 0x80105834U;
    GameFunction draw = 0x80101870U;
    uint16_t unknown_18 = 0;
    // In units, or 0 for the usual. Kazooie's is a fraction of 0x400 instead.
    uint16_t draw_distance = 0;
    float shadow_scale = 0.0F;
    uint16_t gone_if_flag = 0; // Tooie's or Kazooie's (kazooie_save.hpp)
    uint32_t flags_24 = 0;
    GameFunction function_28;
    GameFunction function_2c;
    // Bytes of its own data, read back with func_80100094(actor, 0 or 1).
    uint16_t local_size = 0;
    uint16_t local_size_second = 0;
    GameFunction init;
    GameFunction create = 0x80107C2CU;
    uint32_t flags_3c = 0;
    GameFunction on_message;
    GameFunction function_44;
};

// Returns false, and says why on stderr, for a bad or repeated id.
bool register_actor(const ActorDef& def);

// Use Tooie's own object wherever Kazooie placed this one.
bool alias_actor(uint32_t kazooie_id, uint32_t tooie_id);

// The id to write in a map layout for a Kazooie object, or 0 if it has not been
// ported: leave those out.
uint16_t layout_actor_id(uint32_t kazooie_id);

// For the hooks. The address of the "get info" function for an object id, or 0.
uint32_t actor_info_function(uint32_t tooie_id);

// For tooie_lookup_func. The function behind an address made here, or null.
recomp_func_t* find_game_function(uint32_t address);

} // namespace tooie::kazooie

#endif
