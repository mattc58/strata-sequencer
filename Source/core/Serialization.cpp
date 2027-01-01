#include "Layer.h"
#include "Song.h"

#include <cstddef>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <optional>

namespace strata
{

using nlohmann::json;

void to_json (json& j, const Song& song)
{
    j = json {
        { "bpm", song.bpm },
        { "layers", song.layers },
        { "version", 1 }
    };
}

void from_json (const json& j, Song& song)
{
    j.at ("bpm").get_to (song.bpm);
    j.at ("layers").get_to (song.layers);
}

void to_json (json& j, const Layer& layer)
{
    j = json {
        { "name", layer.name },
        { "destination_channel", layer.destination.channel },
        { "destination_portId", layer.destination.portId },
        { "mode", layer.mode },
        { "lengthInSteps", layer.lengthInSteps },
        { "ticksPerStep", layer.ticksPerStep },
        { "muted", layer.muted },
        { "steps", layer.steps }
    };
}

void from_json (const json& j, Layer& layer)
{
    j.at ("name").get_to (layer.name);
    j.at ("destination_channel").get_to (layer.destination.channel);
    j.at ("destination_portId").get_to (layer.destination.portId);
    j.at ("mode").get_to (layer.mode);
    j.at ("lengthInSteps").get_to (layer.lengthInSteps);
    layer.lengthInSteps = std::clamp(layer.lengthInSteps, static_cast<std::size_t>(1), Layer::maxLengthInSteps);
    j.at ("ticksPerStep").get_to (layer.ticksPerStep);
    j.at ("muted").get_to (layer.muted);
    j.at ("steps").get_to (layer.steps);

    layer.steps.resize (static_cast<std::size_t> (Layer::maxLengthInSteps));
}

void to_json (json& j, const Step& step)
{
    j = json {
        { "enabled", step.enabled },
        { "note", step.notes[0] },
        { "gateInSteps", step.gateInSteps }
    };
}

void from_json (const json& j, Step& step)
{
    j.at ("enabled").get_to (step.enabled);
    if (j.contains ("note") && ! j["note"].is_null())
        step.notes[0] = j["note"].get<int>();
    else
        step.notes[0] = std::nullopt;
    step.gateInSteps = j.value ("gateInSteps", step.gateInSteps);
}

} // namespace strata
