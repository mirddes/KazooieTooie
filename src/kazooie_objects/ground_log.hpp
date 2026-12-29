#ifndef __TOOIE_KAZOOIE_GROUND_LOG_HPP__
#define __TOOIE_KAZOOIE_GROUND_LOG_HPP__

#include <cstdint>
#include <span>

namespace tooie::kazooie {

// With KT_GROUND_LOG set to the number of one of Kazooie's level models (0x....),
// writes how that model draws its mipmapped textures to stderr, once, as it is
// converted. For finding out why the hill in Spiral Mountain has no grass.
void log_ground(uint32_t model_id, std::span<const uint8_t> kazooie_model);

} // namespace tooie::kazooie

#endif
