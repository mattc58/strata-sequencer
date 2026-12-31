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

    bool cellIsOn (std::size_t layerIndex, std::size_t step) const
    {
        return layers[layerIndex].steps[step].enabled;
    }
};

// serialization functions
void to_json (json&, const Song&);
void from_json (const json&, Song&);

} // namespace strata
