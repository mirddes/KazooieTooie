#ifndef __TOOIE_KAZOOIE_MODELS_HPP__
#define __TOOIE_KAZOOIE_MODELS_HPP__

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

// Kazooie's characters and objects, for Tooie to load: their models, animations
// and sprites, converted in memory from the player's own ROM at startup.
namespace tooie::kazooie {

// The Tooie asset number that a Kazooie model, animation or sprite is kept at,
// or 0 if there is no such asset. The numbers never change and don't need the
// ROM, so this can be used at any time, including to fill in a static table.
uint16_t tooie_asset(uint16_t kazooie_asset);

// The box around a Kazooie model's vertices, in its own coordinates, once
// convert_objects has read it. `known` is false before that, and for other assets.
struct ModelBox {
    bool known = false;
    std::array<int16_t, 3> least{};
    std::array<int16_t, 3> most{};
};
ModelBox model_box(uint16_t kazooie_asset);

struct NewAsset {
    uint16_t slot = 0; // Tooie asset number
    uint8_t flags = 0; // Tooie's asset table flags
    std::vector<uint8_t> bytes; // as stored in the ROM, so already packed
};

struct ObjectReport {
    uint32_t models = 0;
    uint32_t animations = 0;
    uint32_t sprites = 0;
    uint32_t failed = 0;
    size_t bytes = 0; // once unpacked
};

// Converts everything that tooie_asset has a number for, sorted by slot. Every
// slot in use is there, and so is the one that ends each run of slots; both a
// failure and an end have no bytes.
std::vector<NewAsset> convert_objects(std::span<const uint8_t> kazooie_rom,
                                      ObjectReport& report);

// Converts them and appends them to the Tooie ROM image the game reads. Changes
// nothing, and reports nothing converted, if a slot turns out to be in use.
ObjectReport add_objects(std::vector<uint8_t>& tooie_rom,
                         std::span<const uint8_t> kazooie_rom);

// The converters by themselves. Each returns an unpacked Tooie file, or an empty
// vector with `error` filled in if anything in the file is not understood.
//
// Models keep Kazooie's numbers for bones, meshes, switchable parts and
// reference points. Reference points go up to 32, so Tooie's table has to be
// enlarged with the two patches in the README before one of these is drawn.
std::vector<uint8_t> convert_object_model(std::span<const uint8_t> model,
                                          std::string& error);
std::vector<uint8_t> convert_object_animation(std::span<const uint8_t> animation,
                                              std::string& error);
std::vector<uint8_t> convert_object_sprite(std::span<const uint8_t> sprite,
                                           std::string& error);

} // namespace tooie::kazooie

#endif
