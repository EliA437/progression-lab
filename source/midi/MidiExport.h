#pragma once

#include "../engine/Chord.h"
#include <juce_core/juce_core.h>

namespace pl
{

    // MIDI resolution used for every exported clip (ticks per quarter note).
    inline constexpr int kTicksPerQuarter = 960;

    // Writes `prog` in `key` to a new, timestamped .mid file in
    // <tempDirectory>/ProgressionLab/ and returns it.
    // Returns an invalid juce::File (getFullPathName() is empty) if the write fails.
    // No UI code: the drag handle and "Save MIDI…" button just call this.
    juce::File writeProgressionToMidi (const Progression& prog, const Key& key);

} // namespace pl
