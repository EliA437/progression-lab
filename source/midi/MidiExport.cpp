#include "MidiExport.h"

#include "../engine/ChordNotes.h"
#include <juce_audio_basics/juce_audio_basics.h>

namespace pl
{

    namespace
    {

        // <tempDirectory>/ProgressionLab/, created if it doesn't exist.
        juce::File exportFolder()
        {
            auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ProgressionLab");
            dir.createDirectory(); // no-op if it already exists
            return dir;
        }

        // e.g. Progression_20261128-205412-317.mid
        // A new name every time, so the DAW never reuses a cached clip.
        // getNonexistentChildFile adds a suffix if two exports land in the same millisecond.
        juce::File timestampedFile (const juce::File& dir)
        {
            const auto now = juce::Time::getCurrentTime();
            const auto stamp = now.formatted ("%Y%m%d-%H%M%S") + "-" + juce::String (now.getMilliseconds()).paddedLeft ('0', 3);
            return dir.getNonexistentChildFile ("Progression_" + stamp, ".mid", false);
        }

    } // namespace

    juce::File writeProgressionToMidi (const Progression& prog, const Key& key)
    {
        juce::MidiMessageSequence seq;

        // 120 bpm, 4/4 at tick 0 so DAWs place the clip correctly.
        seq.addEvent (juce::MidiMessage::tempoMetaEvent (500000), 0.0); // 500,000 µs per beat
        seq.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0.0);

        double tick = 0.0;
        for (const auto& chord : prog)
        {
            const double len = chord.beats * kTicksPerQuarter;

            for (int note : chordToNotes (chord, key))
            {
                seq.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), tick);
                // End one tick early: if the next chord repeats a note (vi→IV shares A and C),
                // its note-on would otherwise land on the same tick as this note-off, and some
                // DAWs order them wrong and drop the note.
                seq.addEvent (juce::MidiMessage::noteOff (1, note), tick + len - 1.0);
            }

            tick += len;
        }

        // Puts the clip end exactly on the last bar line, instead of one tick early.
        seq.addEvent (juce::MidiMessage::endOfTrack(), tick);
        seq.updateMatchedPairs();

        juce::MidiFile midi;
        midi.setTicksPerQuarterNote (kTicksPerQuarter);
        midi.addTrack (seq);

        auto file = timestampedFile (exportFolder());

        {
            juce::FileOutputStream out (file);
            if (!out.openedOk() || !midi.writeTo (out))
                return {};
            out.flush();
        } // stream closes here, before anyone tries to read or drag the file

        return file;
    }

} // namespace pl
