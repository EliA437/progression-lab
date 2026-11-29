#include "midi/MidiExport.h"

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

#include <map>
#include <set>

TEST_CASE ("writeProgressionToMidi writes I-V-vi-IV in C", "[midi]")
{
    const pl::Progression prog = { { 0, "maj" }, { 7, "maj" }, { 9, "min" }, { 5, "maj" } };
    const pl::Key key { 0, false }; // C major

    const auto file = pl::writeProgressionToMidi (prog, key);

    REQUIRE (file.existsAsFile());
    CHECK (file.hasFileExtension (".mid"));
    CHECK (file.getParentDirectory().getFileName() == "ProgressionLab");

    // Read it back the way a DAW would.
    juce::MidiFile midi;
    {
        juce::FileInputStream in (file);
        REQUIRE (in.openedOk());
        REQUIRE (midi.readFrom (in));
    }

    CHECK (midi.getTimeFormat() == pl::kTicksPerQuarter); // 960 PPQ
    REQUIRE (midi.getNumTracks() == 1);

    // Group note-ons by start tick, and remember each note-off.
    std::map<int, std::set<int>> chordsByTick; // start tick -> notes
    std::multimap<int, int> noteOffs; // note -> tick
    const auto* track = midi.getTrack (0);
    for (const auto* ev : *track)
    {
        const auto& m = ev->message;
        const int t = (int) m.getTimeStamp();
        if (m.isNoteOn())
            chordsByTick[t].insert (m.getNoteNumber());
        else if (m.isNoteOff())
            noteOffs.emplace (m.getNoteNumber(), t);
    }

    // 4 chords, one bar (3840 ticks) apart.
    const std::map<int, std::set<int>> expected = {
        { 0, { 48, 60, 64, 67 } }, // I   C  (bass C)
        { 3840, { 55, 67, 71, 74 } }, // V   G  (bass G)
        { 7680, { 57, 69, 72, 76 } }, // vi  Am (bass A)
        { 11520, { 53, 65, 69, 72 } }, // IV  F  (bass F)
    };
    CHECK (chordsByTick.size() == 4);
    CHECK (chordsByTick == expected);

    // Every note ends 1 tick before the next bar.
    for (const auto& [start, notes] : expected)
        for (int note : notes)
        {
            bool found = false;
            auto [lo, hi] = noteOffs.equal_range (note);
            for (auto it = lo; it != hi; ++it)
                found |= (it->second == start + 3840 - 1);
            CHECK (found);
        }

    // Total length: exactly 4 bars.
    CHECK (static_cast<int> (midi.getLastTimestamp()) == 4 * 3840);

    file.deleteFile();
}

TEST_CASE ("writeProgressionToMidi gives each export a new file", "[midi]")
{
    const pl::Progression prog = { { 0, "maj" } };
    const auto a = pl::writeProgressionToMidi (prog, {});
    const auto b = pl::writeProgressionToMidi (prog, {});

    CHECK (a.existsAsFile());
    CHECK (b.existsAsFile());
    CHECK (a != b);

    a.deleteFile();
    b.deleteFile();
}
