# Strata Sequencer

A standalone desktop MIDI sequencer for multi-layer, multi-instrument songs.
macOS first; Windows and Linux where JUCE makes it cheap.

- **Layers** are Strata's tracks. Each layer sends to a *MIDI output port and
  a channel*, so one song can drive a Moog Muse, a Subharmonicon, a
  Eurorack MIDI-to-CV interface and a soft synth at the same time.
- Each layer has a **mode**: Standard, Chord, Arpeggio or Generative.
- One big grid shows every layer, or any subset of them.
- MIDI only, no CV.

> Status: skeleton. The window, grid, themes and MIDI output routing work. The
> sequencer engine, layer modes, clock and generators are stubs (see below).

## Building on macOS

Requirements:

- Xcode command line tools: `xcode-select --install`
- CMake 3.24 or newer and Ninja: `brew install cmake ninja`

```sh
git clone https://github.com/mattc58/strata-sequencer.git
cd strata-sequencer
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
open "build/StrataSequencer_artefacts/Debug/Strata Sequencer.app"
```

The first configure downloads JUCE (about a minute). After that, builds are incremental.

Run the tests:

```sh
ctest --test-dir build --output-on-failure   # tests that should pass today
./build/strata_tests "[matt]"                # tests waiting on the stubs
```

Prefer Xcode? `cmake -B build-xcode -G Xcode` and open the generated project.
Prefer CLion or VS Code? Open the folder; both pick up `CMakeLists.txt` directly.

### How JUCE is pulled in

`CMakeLists.txt` uses CMake's `FetchContent` to clone JUCE at a pinned release
tag (`8.0.15`) into `build/_deps`. No submodule to remember to init, and the
version lives in one line. Upgrading JUCE means changing that tag.

If you already have a JUCE checkout (or want to build offline), point CMake at it:

```sh
cmake -B build -G Ninja -DFETCHCONTENT_SOURCE_DIR_JUCE=$HOME/src/JUCE
```

## Trying the MIDI routing

On macOS, Strata creates a virtual MIDI output named **Strata** while it is
running. Pick it as the MIDI input in Pigments, VCV Rack (MIDI-CV module, driver
"CoreMIDI") or a REAPER track. Hardware synths and the IAC Driver show up in the
same list.

Click a layer's name in the grid, pick an **Output** and **Channel** in the bar at
the bottom, then press **Test note** to hear a short C4. **Panic** sends All
Notes Off everywhere.

**Play** only animates the playhead for now; nothing is sequenced yet.

## Code layout

```
Source/
  core/   Plain C++20, no JUCE. The musical heart. Builds in seconds, unit-tested.
  app/    JUCE: window, grid, themes, MIDI ports.
tests/    Catch2 tests for core/.
```

### Who writes what

This is a hobby project where Matt writes the musical core and Claude handles
plumbing. Files marked `TODO(Matt)` are stubs with an interface sketch and a
short note on approach. They compile and do nothing.

| File | Owner | What it's for |
| --- | --- | --- |
| `core/Sequencer.h` | Matt | Song + tick range in, MIDI events out |
| `core/Clock.h` | Matt | Ticks to wall-clock time; internal tempo and MIDI clock follow |
| `core/LayerMode.h` | Matt | Standard, Chord, Arpeggio, Generative |
| `core/Euclidean.h` | Matt | Euclidean rhythms |
| `core/Scale.h` | Matt | Scales, quantizing, scale degrees |
| `core/Harmony.h` | Matt | Chords that fit a bass line |
| `core/Layer.h` | shared | Data model; the step content is Matt's |
| `core/Types.h` | Claude | Tick, TickRange, MidiDestination, MidiEvent |
| `app/*` | Claude | Window, grid, themes, MIDI port handling |

Time inside `core/` is always in ticks at 960 PPQ (divisible by 24, so MIDI
clock pulses fall on whole ticks). Only the Clock knows about seconds.

## Roadmap (plumbing side)

- Playback thread: lookahead scheduler connecting Clock, Sequencer and MIDI outputs
- MIDI clock out and in (start, stop, continue, song position) for REAPER and other DAWs
- Save and load projects
- MIDI file export
- Maybe later: an AU/VST3 plugin build sharing `core/`

## License

AGPL-3.0-or-later, to match JUCE's open-source license. See [LICENSE](LICENSE).
