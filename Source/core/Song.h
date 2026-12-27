#pragma once

#include "Layer.h"

#include <nlohmann/json.hpp>
#include <vector>

namespace strata
{

using nlohmann::json;

struct Song
{
    double bpm = 120.0;
    std::vector<Layer> layers;
    // TODO(Matt): song-level scale/key, swing, and how layers combine
    // into sections or a song arrangement.
};

// serialization functions
void to_json (json&, const Song&);
void from_json (const json&, Song&);

} // namespace strata
