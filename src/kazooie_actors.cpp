#include "kazooie_actors.hpp"

#include <array>
#include <bit>
#include <cstdio>
#include <memory>
#include <utility>

#include "librecomp/addresses.hpp"

namespace tooie::kazooie {
namespace {

// Addresses the game has no memory at, so none can be a real function. They
// are only ever looked up, never read.
constexpr uint32_t kFunctionBase = 0x9F800000U;
constexpr uint32_t kInfoSize = 0x48;

struct Entry {
    ActorDef def;
    uint32_t info = 0; // where Tooie finds the record, once it has been asked for
};

std::array<std::unique_ptr<Entry>, kActorCount> g_actors;
std::array<uint16_t, kActorCount> g_aliases{};

std::vector<recomp_func_t*>& functions() {
    static std::vector<recomp_func_t*> list; // used by static GameFunctions
    return list;
}

uint32_t allocate(uint8_t* rdram, size_t size) {
    void* const at = recomp::alloc(rdram, size);
    if (at == nullptr) return 0;
    return static_cast<uint32_t>(static_cast<uint8_t*>(at) - rdram) + 0x80000000U;
}

gpr guest(uint32_t address) { return static_cast<int32_t>(address); }

uint32_t build_info(uint8_t* rdram, const ActorDef& def) {
    uint32_t animations = 0;
    if (!def.animations.empty()) {
        animations = allocate(rdram, def.animations.size() * 8);
        if (animations == 0) return 0;
        gpr at = guest(animations);
        for (const ActorAnimation& animation : def.animations) {
            MEM_W(0, at) = std::bit_cast<int32_t>(animation.seconds);
            MEM_H(4, at) = static_cast<int16_t>(animation.asset);
            MEM_H(6, at) = static_cast<int16_t>(animation.flags);
            at += 8;
        }
    }
    const uint32_t info = allocate(rdram, kInfoSize);
    if (info == 0) return 0;
    const gpr at = guest(info);
    const auto word = [&](uint32_t offset, uint32_t value) {
        MEM_W(offset, at) = static_cast<int32_t>(value);
    };
    const auto half = [&](uint32_t offset, uint32_t value) {
        MEM_H(offset, at) = static_cast<int16_t>(value);
    };
    half(0x00, def.marker);
    half(0x02, kActorBase + def.kazooie_id);
    half(0x04, def.model);
    half(0x06, def.start_state);
    word(0x08, animations);
    word(0x0C, def.update.address());
    word(0x10, def.update_second.address());
    word(0x14, def.draw.address());
    half(0x18, def.unknown_18);
    half(0x1A, def.draw_distance);
    word(0x1C, std::bit_cast<uint32_t>(def.shadow_scale));
    half(0x20, def.gone_if_flag);
    half(0x22, 0);
    word(0x24, def.flags_24);
    word(0x28, def.function_28.address());
    word(0x2C, def.function_2c.address());
    half(0x30, def.local_size);
    half(0x32, def.local_size_second);
    word(0x34, def.init.address());
    word(0x38, def.create.address());
    word(0x3C, def.flags_3c);
    word(0x40, def.on_message.address());
    word(0x44, def.function_44.address());
    return info;
}

// The game calls "get info" with no arguments, and keeps its address in each
// object to call again, so every object needs a function of its own.
template <size_t Index> void get_info(uint8_t* rdram, recomp_context* ctx) {
    Entry& entry = *g_actors[Index];
    if (entry.info == 0) entry.info = build_info(rdram, entry.def);
    ctx->r2 = guest(entry.info);
}

template <size_t... Index>
constexpr std::array<recomp_func_t*, sizeof...(Index)> make_getters(
    std::index_sequence<Index...>) {
    return {&get_info<Index>...};
}
constexpr auto kGetters = make_getters(std::make_index_sequence<kActorCount>());

} // namespace

GameFunction::GameFunction(recomp_func_t* function) {
    if (function == nullptr) return;
    auto& list = functions();
    size_t index = 0;
    while (index < list.size() && list[index] != function) index++;
    if (index == list.size()) list.push_back(function);
    address_ = kFunctionBase + static_cast<uint32_t>(kActorCount + index) * 4;
}

bool register_actor(const ActorDef& def) {
    if (def.kazooie_id == 0 || def.kazooie_id >= kActorCount) {
        std::fprintf(stderr, "[kazooie] bad object id 0x%X\n", def.kazooie_id);
        return false;
    }
    if (g_actors[def.kazooie_id] || g_aliases[def.kazooie_id] != 0) {
        std::fprintf(stderr, "[kazooie] object 0x%X is registered twice\n",
                     def.kazooie_id);
        return false;
    }
    g_actors[def.kazooie_id] = std::make_unique<Entry>(Entry{def, 0});
    return true;
}

bool alias_actor(uint32_t kazooie_id, uint32_t tooie_id) {
    if (kazooie_id == 0 || kazooie_id >= kActorCount || tooie_id == 0 ||
        tooie_id >= kActorBase || g_actors[kazooie_id] ||
        g_aliases[kazooie_id] != 0) {
        std::fprintf(stderr, "[kazooie] cannot use Tooie's object 0x%X for 0x%X\n",
                     tooie_id, kazooie_id);
        return false;
    }
    g_aliases[kazooie_id] = static_cast<uint16_t>(tooie_id);
    return true;
}

uint16_t layout_actor_id(uint32_t kazooie_id) {
    if (kazooie_id >= kActorCount) return 0;
    if (g_actors[kazooie_id]) return static_cast<uint16_t>(kActorBase + kazooie_id);
    return g_aliases[kazooie_id];
}

uint32_t actor_info_function(uint32_t tooie_id) {
    const uint32_t index = tooie_id - kActorBase;
    if (index >= kActorCount || !g_actors[index]) return 0;
    return kFunctionBase + index * 4;
}

recomp_func_t* find_game_function(uint32_t address) {
    if (address < kFunctionBase || address % 4 != 0) return nullptr;
    size_t index = (address - kFunctionBase) / 4;
    if (index < kActorCount) return g_actors[index] ? kGetters[index] : nullptr;
    index -= kActorCount;
    return index < functions().size() ? functions()[index] : nullptr;
}

} // namespace tooie::kazooie
