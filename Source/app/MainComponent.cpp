
#include <cstddef>
#include <iterator>
#include <nlohmann/json.hpp>
#include <optional>

#include "app/MainComponent.h"
#include "app/PlaybackEngine.h"
#include "core/Layer.h"
#include "core/Types.h"
#include "juce_events/juce_events.h"

using nlohmann::json;

namespace strata
{

MainComponent::MainComponent() : playbackEngine (song, midiOutputs)
{
    // Simple, temporary "load last sequencer"
    bool loaded = false;

    try
    {
        auto file = getAutosaveFile();
        if (file.existsAsFile())
        {
            auto saved = file.loadFileAsString().toStdString();
            auto savedSong = json::parse (saved).get<Song>();

            if (savedSong.layers.size() >= numDefaultLayers)
            {
                song = std::move (savedSong);
                loaded = true;
            }
        }
    }
    catch (const std::exception& e)
    {
        DBG ("could not load saved song: " << e.what());
    }

    if (! loaded)
    {
        // A starter song: eight layers on Strata's virtual port (or the first
        // hardware port where there is no virtual port), channels 1-8.
        const auto ports = midiOutputs.availablePorts();
        const auto defaultPort = ports.empty() ? std::string {} : ports.front().id.toStdString();
        constexpr std::array modes { LayerModeKind::Standard, LayerModeKind::Chord,
                                     LayerModeKind::Arpeggio, LayerModeKind::Generative };

        for (std::size_t i = 0; i < numDefaultLayers; ++i)
        {
            Layer layer;
            layer.name = "Layer " + std::to_string (i + 1);
            layer.destination = { defaultPort, static_cast<int> (i) + 1 };
            layer.mode = modes[i % modes.size()];
            song.layers.push_back (std::move (layer));
        }
    }

    // --- Top bar -----------------------------------------------------------
    titleLabel.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    addAndMakeVisible (titleLabel);

    playButton.setClickingTogglesState (true);
    playButton.setTooltip ("Plays the sequence");
    playButton.onClick = [this] { togglePlayback(); };
    addAndMakeVisible (playButton);

    tempoSlider.setRange (20.0, 300.0, 1.0);
    tempoSlider.setValue (song.bpm);
    tempoSlider.onValueChange = [this] {
        song.bpm = tempoSlider.getValue();
        playbackEngine.setTempo(song.bpm); };
    addAndMakeVisible (tempoSlider);

    addAndMakeVisible (viewLabel);
    showAllButton.onClick = [this] {
        for (auto& toggle : layerToggles)
            toggle.setToggleState (true, juce::dontSendNotification);
        updateVisibleLayers();
    };
    addAndMakeVisible (showAllButton);

    for (std::size_t i = 0; i < layerToggles.size(); ++i)
    {
        auto& toggle = layerToggles[i];
        toggle.setButtonText (juce::String (i + 1));
        toggle.setClickingTogglesState (true);
        toggle.setToggleState (true, juce::dontSendNotification);
        toggle.onClick = [this] { updateVisibleLayers(); };
        addAndMakeVisible (toggle);
    }

    themeButton.onClick = [this] { applyTheme (theme.name == "Night" ? Theme::paper() : Theme::night()); };
    addAndMakeVisible (themeButton);

    panicButton.setTooltip ("Send All Notes Off on every channel of every open output");
    panicButton.onClick = [this] {
        playButton.setToggleState (false, juce::sendNotificationSync);
        midiOutputs.panic();
    };
    addAndMakeVisible (panicButton);

    // --- Grid --------------------------------------------------------------
    layerGrid.describeDestination = [this] (const Layer& layer) {
        return midiOutputs.displayName (juce::String (layer.destination.portId))
               + "  ·  ch " + juce::String (layer.destination.channel);
    };
    layerGrid.onLayerSelected = [this] (std::size_t index) { selectLayer (index); };

    // handle the "show note grid" action
    layerGrid.onLayerOpened = [this] (std::size_t index) {
        noteGrid.setLayer (index);
        layerGrid.setVisible (false);
        noteGrid.setVisible (true);
    };
    addChildComponent (noteGrid);

    addAndMakeVisible (layerGrid);

    // --- Inspector ---------------------------------------------------------
    inspectorTitle.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    addAndMakeVisible (inspectorTitle);
    addAndMakeVisible (outputLabel);
    addAndMakeVisible (outputBox);
    addAndMakeVisible (channelLabel);
    addAndMakeVisible (channelBox);
    addAndMakeVisible (testNoteButton);
    addAndMakeVisible (clearLayerButton);

    addAndMakeVisible (layerLengthLabel);
    layerLengthSlider.setRange (1.0, Layer::maxLengthInSteps, 1.0);
    layerLengthSlider.onValueChange = [this] {
        this->selectedLayer().lengthInSteps = static_cast<std::size_t>(this->layerLengthSlider.getValue());
        layerGrid.repaint();
        noteGrid.repaint();
    };
    addAndMakeVisible (layerLengthSlider);

    for (int channel = 1; channel <= 16; ++channel)
        channelBox.addItem (juce::String (channel), channel);

    outputBox.onChange = [this] {
        const auto index = outputBox.getSelectedItemIndex();
        if (index >= 0 && static_cast<std::size_t> (index) < outputChoices.size())
        {
            selectedLayer().destination.portId = outputChoices[static_cast<std::size_t> (index)].id.toStdString();
            layerGrid.repaint();
        }
    };
    channelBox.onChange = [this] {
        selectedLayer().destination.channel = channelBox.getSelectedId();
        layerGrid.repaint();
    };
    testNoteButton.onClick = [this] { midiOutputs.sendTestNote (selectedLayer().destination); };
    clearLayerButton.onClick = [this] {
        layerGrid.clearLayer();
        noteGrid.repaint();
    };

    midiOutputs.onPortsChanged = [this] {
        refreshOutputChoices();
        layerGrid.repaint();
    };

    refreshOutputChoices();
    updateVisibleLayers();
    selectLayer (0);
    applyTheme (theme);

    setSize (1200, 760);
}

MainComponent::~MainComponent()
{
    // auto-save (to be replaced later with real save/load)
    json j = song;
    // TODO: make this not platform specific
    auto file = getAutosaveFile();
    file.getParentDirectory().createDirectory();
    if (! file.replaceWithText (j.dump()))
        DBG ("Could not autosave file: " << file.getFullPathName());

    setLookAndFeel (nullptr);
}

// return a file used for (temporary) autosave/load feature
juce::File MainComponent::getAutosaveFile()
{
    auto file = juce::File::getSpecialLocation (
                    juce::File::userApplicationDataDirectory)
                    .getChildFile ("Application Support")
                    .getChildFile ("Strata Sequencer")
                    .getChildFile ("last-song.json");

    return file;
}

void MainComponent::applyTheme (const Theme& newTheme)
{
    theme = newTheme;
    theme.applyTo (lookAndFeel);
    setLookAndFeel (&lookAndFeel);
    // setLookAndFeel does nothing when it's given the same object again, so
    // tell the child components that its colours have changed.
    sendLookAndFeelChange();

    layerGrid.setTheme (theme);
    noteGrid.setTheme (theme);
    themeButton.setButtonText ("Theme: " + theme.name);
    titleLabel.setColour (juce::Label::textColourId, theme.accent);

    // Each layer toggle wears its layer's colour when on.
    for (std::size_t i = 0; i < layerToggles.size(); ++i)
    {
        layerToggles[i].setColour (juce::TextButton::buttonOnColourId, theme.layerColour (i));
        layerToggles[i].setColour (juce::TextButton::textColourOnId, theme.background);
    }

    refreshInspector(); // its title wears the selected layer's colour

    repaint();
}

void MainComponent::updateVisibleLayers()
{
    std::vector<std::size_t> visible;
    for (std::size_t i = 0; i < layerToggles.size() && i < song.layers.size(); ++i)
        if (layerToggles[i].getToggleState())
            visible.push_back (i);

    layerGrid.setVisibleLayers (std::move (visible));
    noteGrid.setVisible (false);
    layerGrid.setVisible (true);
}

void MainComponent::selectLayer (std::size_t layerIndex)
{
    selectedLayerIndex = layerIndex;
    layerGrid.setSelectedLayer (layerIndex);
    refreshInspector();
}

void MainComponent::refreshOutputChoices()
{
    outputChoices = midiOutputs.availablePorts();
    refreshInspector();
}

void MainComponent::refreshInspector()
{
    const auto& layer = selectedLayer();
    inspectorTitle.setText (juce::String (layer.name), juce::dontSendNotification);
    inspectorTitle.setColour (juce::Label::textColourId, theme.layerColour (selectedLayerIndex));

    outputBox.clear (juce::dontSendNotification);
    int selectedIndex = -1;
    for (std::size_t i = 0; i < outputChoices.size(); ++i)
    {
        outputBox.addItem (outputChoices[i].name, static_cast<int> (i) + 1);
        if (outputChoices[i].id.toStdString() == layer.destination.portId)
            selectedIndex = static_cast<int> (i);
    }

    outputBox.setTextWhenNothingSelected (layer.destination.portId.empty() ? "Choose an output" : "Missing device");
    outputBox.setTextWhenNoChoicesAvailable ("No MIDI outputs found");
    outputBox.setSelectedItemIndex (selectedIndex, juce::dontSendNotification);
    channelBox.setSelectedId (layer.destination.channel, juce::dontSendNotification);

    layerLengthSlider.setValue(static_cast<double>(layer.lengthInSteps), juce::dontSendNotification);
}

void MainComponent::togglePlayback()
{
    // start the sequencer playback
    if (playButton.getToggleState())
    {
        startTimerHz (60);
        playButton.setButtonText ("Stop");
        layerGrid.setPlayheadStep (0);
        noteGrid.setPlayheadStep (0);

        playbackEngine.start (song.bpm);
    }
    else
    {
        stopTimer();

        playbackEngine.stop();

        playButton.setButtonText ("Play");
        layerGrid.setPlayheadStep (std::nullopt);
        noteGrid.setPlayheadStep (std::nullopt);
    }
}

void MainComponent::timerCallback()
{
    // NOTE: this assumes 16th note steps, which won't be the case when I add
    // support for different ticksPerStep
    auto position = playbackEngine.position() / (kTicksPerQuarter / 4);
    layerGrid.setPlayheadStep (static_cast<std::size_t> (position));
    noteGrid.setPlayheadStep (static_cast<std::size_t> (position));
}

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (theme.background);

    // Panels behind the top bar and inspector.
    g.setColour (theme.panel);
    g.fillRect (getLocalBounds().removeFromTop (52));
    g.fillRect (getLocalBounds().removeFromBottom (56));
}

void MainComponent::resized()
{
    auto area = getLocalBounds();

    auto top = area.removeFromTop (52).reduced (12, 10);
    titleLabel.setBounds (top.removeFromLeft (110));
    playButton.setBounds (top.removeFromLeft (72));
    top.removeFromLeft (8);
    tempoSlider.setBounds (top.removeFromLeft (220));

    panicButton.setBounds (top.removeFromRight (64));
    top.removeFromRight (8);
    themeButton.setBounds (top.removeFromRight (120));
    top.removeFromRight (24);

    for (auto it = layerToggles.rbegin(); it != layerToggles.rend(); ++it)
    {
        it->setBounds (top.removeFromRight (32));
        top.removeFromRight (4);
    }
    showAllButton.setBounds (top.removeFromRight (40));
    top.removeFromRight (4);
    viewLabel.setBounds (top.removeFromRight (44));

    auto bottom = area.removeFromBottom (56).reduced (12, 12);
    inspectorTitle.setBounds (bottom.removeFromLeft (150));
    outputLabel.setBounds (bottom.removeFromLeft (56));
    outputBox.setBounds (bottom.removeFromLeft (280));
    bottom.removeFromLeft (16);
    channelLabel.setBounds (bottom.removeFromLeft (64));
    channelBox.setBounds (bottom.removeFromLeft (70));
    bottom.removeFromLeft (16);
    testNoteButton.setBounds (bottom.removeFromLeft (100));
    bottom.removeFromLeft (16);
    clearLayerButton.setBounds (bottom.removeFromLeft (100));
    bottom.removeFromLeft (16);
    layerLengthLabel.setBounds (bottom.removeFromLeft (100));
    layerLengthSlider.setBounds (bottom.removeFromLeft (180));

    layerGrid.setBounds (area);
    noteGrid.setBounds (area);
}

} // namespace strata
