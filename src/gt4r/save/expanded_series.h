#pragma once

#include "gt4r/menu/game.h"

namespace gt4r::save {

// The original payload keeps six entrants; a marked extended series requires its generation's
// companion file. Never silently load a truncated championship when that file is missing.
int expanded_series_count(const menu::GameState& state);
Bytes encode_expanded_series(const menu::GameState& state);
bool decode_expanded_series(ByteSpan bytes, menu::GameState& state);
std::string expanded_series_file(u32 serial);

} // namespace gt4r::save
