#ifndef __TOOIE_KAZOOIE_MOUNTAIN_CLIFF_HPP__
#define __TOOIE_KAZOOIE_MOUNTAIN_CLIFF_HPP__

#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace tooie::kazooie {

// Tooie's Spiral Mountain with the ledge by the waterfall back on its cliff, instead
// of in pieces at the bottom of the lake. Both are the levels' opaque models, unpacked
// and in Tooie's format. Empty, with `error` filled in, if either is not as expected.
std::vector<uint8_t> mend_cliff(std::span<const uint8_t> tooie,
                                std::span<const uint8_t> kazooie, std::string& error);

} // namespace tooie::kazooie

#endif
