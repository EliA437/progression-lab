#include "engine/Markov.h"

#include <catch2/catch_test_macros.hpp>

namespace
{
    pl::Progression prog (std::initializer_list<std::pair<int, const char*>> chords)
    {
        pl::Progression out;
        for (const auto& [degree, quality] : chords)
            out.push_back ({ degree, quality, -1, 4.0 });
        return out;
    }

    pl::MarkovModel popModel()
    {
        pl::MarkovModel m;
        m.add (false, prog ({ { 0, "maj" }, { 7, "maj" }, { 9, "min" }, { 5, "maj" } }));
        m.add (false, prog ({ { 9, "min" }, { 5, "maj" }, { 0, "maj" }, { 7, "maj" } }));
        m.add (false, prog ({ { 0, "maj" }, { 5, "maj" }, { 9, "min" }, { 7, "maj" } }));
        return m;
    }
}

TEST_CASE ("Markov tokens include the slash bass", "[engine]")
{
    CHECK (pl::MarkovModel::token ({ 9, "min7", -1, 4.0 }) == "9:min7");
    CHECK (pl::MarkovModel::token ({ 0, "maj", 4, 4.0 }) == "0:maj/4");
}

TEST_CASE ("Generated progressions have the asked length and only known chords", "[engine]")
{
    const auto model = popModel();
    std::mt19937 rng (1);
    for (int length : { 4, 8 })
        for (int i = 0; i < 50; ++i)
        {
            const auto result = pl::generate ({ { &model, 1.0 } }, { false, length, 1.0 }, rng);
            REQUIRE (result.has_value());
            REQUIRE (static_cast<int> (result->size()) == length);
            for (const auto& c : *result)
                CHECK (model.chordFor (pl::MarkovModel::token (c)) != nullptr);
        }
}

TEST_CASE ("A zero-weight genre does not leak into a blend", "[engine]")
{
    const auto pop = popModel();
    pl::MarkovModel other;
    other.add (false, prog ({ { 1, "dim" }, { 6, "aug" }, { 1, "dim" }, { 6, "aug" } }));

    std::mt19937 rng (2);
    for (int i = 0; i < 50; ++i)
    {
        const auto result = pl::generate ({ { &pop, 1.0 }, { &other, 0.0 } }, {}, rng);
        REQUIRE (result.has_value());
        for (const auto& c : *result)
            CHECK (pop.chordFor (pl::MarkovModel::token (c)) != nullptr);
    }
}

TEST_CASE ("Generation gives nothing for a mode the data lacks", "[engine]")
{
    const auto model = popModel();
    std::mt19937 rng (3);
    CHECK_FALSE (pl::generate ({ { &model, 1.0 } }, { true, 4, 1.0 }, rng).has_value());
    CHECK_FALSE (pl::generate ({}, {}, rng).has_value());
}
