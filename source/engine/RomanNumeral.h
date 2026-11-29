#pragma once
#include "Chord.h"
#include <algorithm>
#include <cctype>
#include <string>

namespace pl
{

    // Display-only: chords are stored as semitone degrees, and become Roman numerals here.
    // ASCII on purpose (no degree/o-slash symbols) so it renders the same everywhere.

    inline bool isMinorish (const std::string& quality)
    {
        return quality == "min" || quality == "min7" || quality == "min9" || quality == "m7b5"
               || quality == "dim" || quality == "dim7";
    }

    // "V", "bVII", "ii7", "IVmaj7", "I/3" (slash chord: bass as a scale degree).
    inline std::string romanNumeral (const Chord& chord)
    {
        static const char* const numerals[12] = { "I", "bII", "II", "bIII", "III", "IV", "#IV", "V", "bVI", "VI", "bVII", "VII" };
        static const char* const bassDegrees[12] = { "1", "b2", "2", "b3", "3", "4", "b5", "5", "b6", "6", "b7", "7" };

        std::string out = numerals[((chord.degree % 12) + 12) % 12];
        if (isMinorish (chord.quality))
            std::transform (out.begin(), out.end(), out.begin(), [] (unsigned char c) { return static_cast<char> (std::tolower (c)); });

        const std::string& q = chord.quality;
        if (q == "dim" || q == "aug" || q == "sus2" || q == "sus4" || q == "7" || q == "maj7" || q == "m7b5" || q == "dim7" || q == "9"
            || q == "maj9" || q == "11" || q == "13")
            out += q;
        else if (q == "min7")
            out += "7";
        else if (q == "min9")
            out += "9";
        // "maj" and "min" add nothing: case already says it.

        if (chord.bassDegree >= 0 && chord.bassDegree != chord.degree)
            out += std::string ("/") + bassDegrees[chord.bassDegree % 12];
        return out;
    }

    // "I V vi IV"
    inline std::string progressionLabel (const Progression& prog)
    {
        std::string out;
        for (const auto& chord : prog)
        {
            if (! out.empty())
                out += ' ';
            out += romanNumeral (chord);
        }
        return out;
    }

}
