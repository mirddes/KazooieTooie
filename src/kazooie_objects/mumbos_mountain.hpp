#ifndef __TOOIE_KAZOOIE_MUMBOS_MOUNTAIN_HPP__
#define __TOOIE_KAZOOIE_MUMBOS_MOUNTAIN_HPP__

#include <cstdint>

// What the objects of Mumbo's Mountain need to know about each other. For the
// rest of the port, see ../kazooie_mm.hpp.
namespace tooie::kazooie {

namespace mm {

// Kazooie's object numbers.
constexpr uint16_t kBigbutt = 0x04;
constexpr uint16_t kGrublin = 0x06;
constexpr uint16_t kConga = 0x08;
constexpr uint16_t kHut = 0x09;
constexpr uint16_t kChimpy = 0x0F;
constexpr uint16_t kJujuTotem = 0x11;
constexpr uint16_t kThrownOrange = 0x14;
constexpr uint16_t kOrange = 0x29;
constexpr uint16_t kBlueEgg = 0x52;
constexpr uint16_t kOrangePad = 0x57;
constexpr uint16_t kJujuHead = 0x59;
constexpr uint16_t kGreenJinjo = 0x62;
constexpr uint16_t kStump = 0xC5;

// Kazooie's Jiggy numbers.
constexpr uint32_t kJujuJiggy = 0x4;
constexpr uint32_t kHutJiggy = 0x5;
constexpr uint32_t kPadJiggy = 0x8;
constexpr uint32_t kChimpyJiggy = 0x9;
constexpr uint32_t kCongaJiggy = 0xA;

// Level flags: forgotten when the player leaves the world. Kazooie's own.
constexpr uint32_t kStumpRaised = 0x0;
constexpr uint32_t kOrangeCarried = 0x1;
constexpr uint32_t kOrangeReturned = 0x2;
constexpr uint32_t kChimpyLeft = 0x3;
constexpr uint32_t kStumpShakes = 0x4;
constexpr uint32_t kWarnedAtPads = 0x6;
constexpr uint32_t kHitByOrange = 0x8;
constexpr uint32_t kWarnedAtTree = 0xA;
// Ours, for what Kazooie keeps in the objects themselves.
constexpr uint32_t kHutsSmashed = 0x80;
constexpr uint32_t kPadsHit = 0x81;
constexpr uint32_t kMetConga = 0x82;
constexpr uint32_t kMetChimpy = 0x83;
constexpr uint32_t kMetJuju = 0x84;
constexpr uint32_t kCongaBeaten = 0x85;
constexpr uint32_t kHeadsGone = 0x88; // and the two after it: a number

bool level_flag(uint32_t flag);
void set_level_flag(uint32_t flag, bool value = true);
bool has_jiggy(uint32_t number);

} // namespace mm

class Thing;
struct Vec;

// An orange that Conga threw has come down here.
void orange_lands(Thing& orange, const Vec& at);

// One of these for each file. Used only by start_mumbos_mountain.
void register_bigbutt();
void register_chimpy();
void register_conga();
void register_grublin();
void register_huts();
void register_juju();
void register_orange_pads();

} // namespace tooie::kazooie

#endif
