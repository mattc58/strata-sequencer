#include "core/Euclidean.h"

namespace strata
{

std::vector<bool> euclideanRhythm (int steps, int /*pulses*/, int /*rotation*/)
{
    // TODO(Matt)
    return std::vector<bool> (static_cast<std::size_t> (steps < 0 ? 0 : steps), false);
}

} // namespace strata
