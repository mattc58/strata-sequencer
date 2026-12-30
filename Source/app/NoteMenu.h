#pragma once

#include "core/Song.h"

#include <stddef.h>
#include <functional>

namespace strata
{

void showNoteMenu (Song& song, std::size_t layerIndex, std::size_t step, std::function<void()> onChange);

}
