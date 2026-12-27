#pragma once

#include "Layer.h"

#include <vector>


namespace strata
{

struct Song
{
    double bpm = 120.0;
    std::vector<Layer> layers;
    // TODO(Matt): song-level scale/key, swing, and how layers combine
    // into sections or a song arrangement.
};

} // namespace strata
