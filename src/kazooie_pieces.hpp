#ifndef __TOOIE_KAZOOIE_PIECES_HPP__
#define __TOOIE_KAZOOIE_PIECES_HPP__

#include <cstdlib>
#include <string_view>

namespace tooie::kazooie {

// Whether a ported part of Kazooie is switched on. KT_OFF lists the ones to
// leave out, with commas between them, to find which one causes a fault.
inline bool piece_on(std::string_view name) {
    const char* const list = std::getenv("KT_OFF");
    std::string_view rest = list == nullptr ? "" : list;
    while (!rest.empty()) {
        const size_t comma = rest.find(',');
        if (rest.substr(0, comma) == name) return false;
        if (comma == std::string_view::npos) break;
        rest.remove_prefix(comma + 1);
    }
    return true;
}

} // namespace tooie::kazooie

#endif
