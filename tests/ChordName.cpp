#include "engine/ChordName.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE ("chordName spells chords in a key", "[engine]")
{
    CHECK (pl::chordName ({ 0, "maj" }, 0) == "C");
    CHECK (pl::chordName ({ 9, "min" }, 0) == "Am");
    CHECK (pl::chordName ({ 7, "7" }, 0) == "G7");
    CHECK (pl::chordName ({ 2, "min7" }, 0) == "Dm7");
    CHECK (pl::chordName ({ 2, "min9" }, 0) == "Dm9");
    CHECK (pl::chordName ({ 0, "maj7" }, 0) == "Cmaj7");
    CHECK (pl::chordName ({ 11, "m7b5" }, 0) == "Bm7b5");
    CHECK (pl::chordName ({ 0, "maj", 4 }, 0) == "C/E");
    CHECK (pl::chordName ({ 0, "maj", 0 }, 0) == "C"); // bass == root
}

TEST_CASE ("chordName transposes with the key", "[engine]")
{
    CHECK (pl::chordName ({ 7, "maj" }, 2) == "A"); // V in D
    CHECK (pl::chordName ({ 9, "min" }, 6) == "Ebm"); // vi in F# is D#m, spelled with flats
    CHECK (pl::chordName ({ 0, "maj", 4 }, 10) == "Bb/D");
    CHECK (pl::chordName ({ 5, "maj" }, 11) == "E"); // wraps past 12
}

TEST_CASE ("chordNames joins a progression", "[engine]")
{
    const pl::Progression prog { { 0, "maj" }, { 7, "maj" }, { 9, "min" }, { 5, "maj" } };
    CHECK (pl::chordNames (prog, 0) == "C G Am F");
    CHECK (pl::chordNames (prog, 2) == "D A Bm G");
}
