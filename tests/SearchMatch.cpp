#include "engine/SearchMatch.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE ("matchesQuery matches consecutive whole words", "[engine]")
{
    CHECK (pl::matchesQuery ("I V vi IV", ""));
    CHECK (pl::matchesQuery ("I V vi IV", "   "));
    CHECK (pl::matchesQuery ("I V vi IV", "vi IV"));
    CHECK (pl::matchesQuery ("I V vi IV", "V vi"));
    CHECK (pl::matchesQuery ("I V vi IV", "I V vi IV"));
    CHECK_FALSE (pl::matchesQuery ("I V vi IV", "I vi")); // not consecutive
    CHECK_FALSE (pl::matchesQuery ("I V vi IV", "IV vi")); // wrong order
    CHECK_FALSE (pl::matchesQuery ("I V", "I V vi")); // longer than the text
}

TEST_CASE ("matchesQuery is case-insensitive and lets the last word be a prefix", "[engine]")
{
    CHECK (pl::matchesQuery ("C G Am F", "am"));
    CHECK (pl::matchesQuery ("C G Am F", "G a")); // typing "Am"
    CHECK (pl::matchesQuery ("Dm9 G13 Cmaj9", "dm9 g1"));
    CHECK_FALSE (pl::matchesQuery ("C G Am F", "m")); // only the start of a word counts
    CHECK_FALSE (pl::matchesQuery ("C G Am F", "g1")); // earlier words must be complete
    CHECK (pl::matchesQuery ("I V vi IV", "v")); // prefix of V and vi
}
