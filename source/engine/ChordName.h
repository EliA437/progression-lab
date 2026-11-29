#pragma once
#include "Chord.h"
#include <string>

namespace pl
{

    // Display-only: "Am7", "C/E", "F#m7b5" for a chord in a given key (tonic 0 = C).
    inline std::string noteName (int pitchClass)
    {
        static const char* const names[12] = { "C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
        return names[((pitchClass % 12) + 12) % 12];
    }

    inline std::string chordName (const Chord& chord, int tonic)
    {
        const std::string& q = chord.quality;
        std::string suffix;
        if (q == "min")
            suffix = "m";
        else if (q == "min7")
            suffix = "m7";
        else if (q == "min9")
            suffix = "m9";
        else if (q != "maj")
            suffix = q; // dim, aug, sus2, sus4, 7, maj7, m7b5, dim7, 9, maj9, 11, 13 read the same as their symbol

        std::string out = noteName (tonic + chord.degree) + suffix;
        if (chord.bassDegree >= 0 && chord.bassDegree != chord.degree)
            out += "/" + noteName (tonic + chord.bassDegree);
        return out;
    }

    // "C G Am F"
    inline std::string chordNames (const Progression& prog, int tonic)
    {
        std::string out;
        for (const auto& chord : prog)
        {
            if (!out.empty())
                out += ' ';
            out += chordName (chord, tonic);
        }
        return out;
    }

}
