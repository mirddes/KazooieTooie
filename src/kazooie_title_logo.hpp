#ifndef __TOOIE_KAZOOIE_TITLE_LOGO_HPP__
#define __TOOIE_KAZOOIE_TITLE_LOGO_HPP__

#include <cstdint>
#include <span>
#include <string>
#include <vector>

// The logo of the title screen, KAZOOIE-TOOIE, put together at startup from the
// logos of the two games' own title screens. No picture is kept here.
namespace tooie::kazooie {

constexpr uint16_t kTooieLogoModel = 0x8A8;
constexpr uint16_t kKazooieLogoModel = 0x54D;

// Tooie's logo model with its pictures repainted. Both models are unpacked, and
// each as its own game keeps it. Empty, with the reason in `error`, if either
// isn't what this expects.
std::vector<uint8_t> make_title_logo(std::span<const uint8_t> tooie,
                                     std::span<const uint8_t> kazooie,
                                     std::string& error);

} // namespace tooie::kazooie

#endif
