#include "core/LayerMode.h"

// TODO(Matt): stub so the app links. Every kind returns a mode that plays nothing.

namespace strata
{

namespace
{
    struct SilentMode final : LayerMode
    {
        void render (const Song&, std::size_t, TickRange, std::vector<ScheduledEvent>&) override {}
    };
} // namespace

std::unique_ptr<LayerMode> makeLayerMode (LayerModeKind)
{
    return std::make_unique<SilentMode>();
}

} // namespace strata
