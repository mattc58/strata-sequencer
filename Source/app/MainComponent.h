#pragma once

#include "app/LayerGrid.h"
#include "app/MidiOutputManager.h"
#include "app/NoteGrid.h"
#include "app/PlaybackEngine.h"
#include "app/Theme.h"
#include "core/Layer.h"
#include "core/Song.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>

namespace strata
{

/** The whole window: transport/view bar on top, the layer grid in the middle,
    and an inspector for the selected layer's MIDI destination at the bottom. */
class MainComponent final : public juce::Component,
                            private juce::Timer
{
public:
    static constexpr std::size_t numDefaultLayers = 8;

    MainComponent();
    ~MainComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    static juce::File getAutosaveFile();
    void applyTheme (const Theme& newTheme);
    void updateVisibleLayers();
    void selectLayer (std::size_t layerIndex);
    void refreshOutputChoices();
    void refreshInspector();
    void togglePlayback();
    void timerCallback() override;

    [[nodiscard]] Layer& selectedLayer() { return song.layers[selectedLayerIndex]; }

    Song song;
    MidiOutputManager midiOutputs;
    PlaybackEngine playbackEngine;
    std::vector<MidiOutputManager::Port> outputChoices;

    Theme theme = Theme::night();
    juce::LookAndFeel_V4 lookAndFeel;

    // Top bar
    juce::Label titleLabel { {}, "STRATA" };
    juce::TextButton playButton { "Play" };
    juce::Slider tempoSlider;
    juce::Label viewLabel { {}, "Show" };
    juce::TextButton showAllButton { "All" };
    std::array<juce::TextButton, numDefaultLayers> layerToggles;
    juce::TextButton themeButton;
    juce::TextButton panicButton { "Panic" };

    LayerGrid layerGrid { song };
    NoteGrid noteGrid { song };

    // Bottom inspector
    juce::Label inspectorTitle;
    juce::Label outputLabel { {}, "Output" };
    juce::ComboBox outputBox;
    juce::Label channelLabel { {}, "Channel" };
    juce::ComboBox channelBox;
    juce::TextButton testNoteButton { "Test note" };
    juce::TextButton clearLayerButton { "Clear" };
    juce::Label layerLengthLabel { {}, "Layer Length" };
    juce::Slider layerLengthSlider;

    std::size_t selectedLayerIndex = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};

} // namespace strata
