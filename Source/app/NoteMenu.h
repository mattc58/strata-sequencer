#pragma once

#include "core/Song.h"

#include <stddef.h>
#include <functional>

namespace strata
{

void showNoteMenu (Song& , std::size_t , std::size_t , std::function<void()> );

}
