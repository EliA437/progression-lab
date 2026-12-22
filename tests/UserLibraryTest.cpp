#include "data/UserLibrary.h"

#include <catch2/catch_test_macros.hpp>
#include <juce_core/juce_core.h>

namespace
{
    pl::LibraryEntry makeEntry (bool minor, std::vector<pl::Chord> chords)
    {
        pl::LibraryEntry e;
        e.minor = minor;
        e.chords = std::move (chords);
        return e;
    }
}

TEST_CASE ("UserLibrary stars, lists and unstars progressions", "[data]")
{
    pl::UserLibrary lib (":memory:");
    const auto a = makeEntry (false, { { 0, "maj", -1, 4 }, { 7, "maj", -1, 4 } });
    const auto b = makeEntry (true, { { 0, "min7", -1, 2 }, { 8, "maj", 3, 2 } });

    CHECK_FALSE (lib.isStarred (a));
    lib.setStarred (a, true);
    lib.setStarred (b, true);
    CHECK (lib.isStarred (a));
    CHECK (lib.isStarred (b));

    const auto list = lib.starred();
    REQUIRE (list.size() == 2);
    CHECK (list[0].minor); // newest first... or equal timestamps, then highest id first
    REQUIRE (list[0].chords.size() == 2);
    CHECK (list[0].chords[1].bassDegree == 3);
    CHECK (list[0].chords[0].beats == 2.0);
    CHECK (list[0].chords[0].quality == "min7");
    CHECK (list[1].label == "I V");

    lib.setStarred (a, false);
    CHECK_FALSE (lib.isStarred (a));
    CHECK (lib.starred().size() == 1);
}

TEST_CASE ("UserLibrary ignores duplicate stars and separates modes", "[data]")
{
    pl::UserLibrary lib (":memory:");
    const auto major = makeEntry (false, { { 0, "maj", -1, 4 } });
    auto minor = major;
    minor.minor = true;

    lib.setStarred (major, true);
    lib.setStarred (major, true);
    CHECK (lib.starred().size() == 1);
    CHECK_FALSE (lib.isStarred (minor));
}

TEST_CASE ("UserLibrary upgrades a version 1 user.db and keeps its stars", "[data]")
{
    const auto path = juce::File::createTempFile (".db");
    {
        SQLite::Database db (path.getFullPathName().toStdString(), SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE);
        db.exec ("CREATE TABLE stars (id INTEGER PRIMARY KEY, mode TEXT NOT NULL, chords TEXT NOT NULL,"
                 " created_at INTEGER NOT NULL, UNIQUE (mode, chords))");
        db.exec ("INSERT INTO stars VALUES (1, 'major', '0:maj:-1:4;', 0)");
        db.exec ("PRAGMA user_version = 1");
    }
    {
        pl::UserLibrary lib (path.getFullPathName().toStdString());
        CHECK (lib.starred().size() == 1);
        CHECK (lib.savedGenerated().empty());
        lib.setSaved (lib.starred().front(), true);
        CHECK (lib.savedGenerated().size() == 1);
    }
    path.deleteFile();
}
