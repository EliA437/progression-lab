#include "engine/RomanNumeral.h"
#include "engine/ChordNotes.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE ("romanNumeral names chords relative to the key", "[engine]")
{
    CHECK (pl::romanNumeral ({ 0, "maj" }) == "I");
    CHECK (pl::romanNumeral ({ 7, "maj" }) == "V");
    CHECK (pl::romanNumeral ({ 9, "min" }) == "vi"); // minor = lower case
    CHECK (pl::romanNumeral ({ 5, "maj" }) == "IV");
    CHECK (pl::romanNumeral ({ 10, "maj" }) == "bVII");
    CHECK (pl::romanNumeral ({ 3, "min" }) == "biii");
    CHECK (pl::romanNumeral ({ 6, "maj" }) == "#IV");
}

TEST_CASE ("romanNumeral shows extensions and slash bass", "[engine]")
{
    CHECK (pl::romanNumeral ({ 2, "min7" }) == "ii7");
    CHECK (pl::romanNumeral ({ 2, "min9" }) == "ii9");
    CHECK (pl::romanNumeral ({ 0, "maj7" }) == "Imaj7");
    CHECK (pl::romanNumeral ({ 7, "7" }) == "V7");
    CHECK (pl::romanNumeral ({ 11, "m7b5" }) == "viim7b5");
    CHECK (pl::romanNumeral ({ 11, "dim" }) == "viidim");
    CHECK (pl::romanNumeral ({ 7, "sus4" }) == "Vsus4");
    CHECK (pl::romanNumeral ({ 0, "maj", 4 }) == "I/3"); // C/E
    CHECK (pl::romanNumeral ({ 0, "maj", 0 }) == "I"); // bass == root: not a slash chord
}

TEST_CASE ("progressionLabel joins chords with spaces", "[engine]")
{
    const pl::Progression prog { { 0, "maj" }, { 7, "maj" }, { 9, "min" }, { 5, "maj" } };
    CHECK (pl::progressionLabel (prog) == "I V vi IV");
    CHECK (pl::progressionLabel ({}) == "");
}

TEST_CASE ("every quality in the dataset is voiced as more than a plain triad", "[engine]")
{
    // Unknown qualities fall back to a major triad; these must not.
    for (const char* q : { "min9", "maj9", "11", "13", "9", "dim7", "m7b5", "maj7", "min7", "7" })
        CHECK (pl::intervalsFor (q).size() >= 4);
    CHECK (pl::intervalsFor ("min9") == std::vector<int> { 0, 3, 7, 10, 14 }); // Dm9 is not D major
}
