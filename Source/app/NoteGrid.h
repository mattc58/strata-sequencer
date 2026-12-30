#pragma once

#include "core/Song.h"
#include "app/Theme.h"

#include "juce_gui_basics/juce_gui_basics.h"

namespace strata
{

class NoteGrid final : public juce::Component
{

public:
    explicit NoteGrid (Song& );

    void setTheme (const Theme& newTheme);
    void setLayer (int layerIndex) { selectedLayerIndex = layerIndex; }

private:
    Song& song;
    int selectedLayerIndex = 0;
    Theme theme = Theme::night();

};

}
