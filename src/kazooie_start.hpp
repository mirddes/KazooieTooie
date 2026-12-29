#ifndef __TOOIE_KAZOOIE_START_HPP__
#define __TOOIE_KAZOOIE_START_HPP__

#include "kazooie_save.hpp"
#include "recomp.h"

// The three ways to begin a new file, chosen in the file select.
namespace tooie::kazooie {

// Offers the choice. Until this is called every new file is Tooie's own.
void allow_starts();

// Kept with the file. Files from before there was a choice are Tooie's.
StartKind start_kind();

// Whether Tooie's opening has played in this file, or the file began after it.
// That is where Bottles dies.
bool tooie_has_opened();

} // namespace tooie::kazooie

#endif
