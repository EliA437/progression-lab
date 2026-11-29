#include "BinaryData.h"
#include "data/ProgressionLibrary.h"

#include <catch2/catch_test_macros.hpp>

namespace
{
    // A tiny in-memory DB built from the real schema, so the test controls the data.
    SQLite::Database makeDb()
    {
        SQLite::Database db (":memory:", SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE);
        db.exec (std::string (BinaryData::schema_sql, BinaryData::schema_sqlSize));
        db.exec ("INSERT INTO genres VALUES ('pop','Pop','base',0), ('lofi','Lo-fi','base',0), ('empty','Empty','base',0)");
        // 1: base pop I V vi IV   2: seed pop i bVII   3: base lofi Dm9-ish with a slash chord
        db.exec ("INSERT INTO progressions VALUES (1,'pop','major','base',0), (2,'pop','minor','seed',0), (3,'lofi','major','base',0)");
        db.exec ("INSERT INTO chords VALUES (1,0,0,'maj',NULL,4), (1,1,7,'maj',NULL,4), (1,2,9,'min',NULL,4), (1,3,5,'maj',NULL,4),"
                 " (2,0,0,'min',NULL,4), (2,1,10,'maj',NULL,4),"
                 " (3,0,2,'min9',NULL,4), (3,1,0,'maj',4,4)");
        return db;
    }
}

TEST_CASE ("ProgressionLibrary lists genres in table order with counts", "[data]")
{
    pl::ProgressionLibrary lib (makeDb());
    const auto genres = lib.genres();

    REQUIRE (genres.size() == 3);
    CHECK (genres[0].slug == "pop");
    CHECK (genres[0].name == "Pop");
    CHECK (genres[0].count == 2);
    CHECK (genres[1].slug == "lofi");
    CHECK (genres[1].count == 1);
    CHECK (genres[2].count == 0); // a genre with no progressions still shows up
}

TEST_CASE ("ProgressionLibrary loads a genre with chords, labels and seeds first", "[data]")
{
    pl::ProgressionLibrary lib (makeDb());

    const auto pop = lib.loadGenre ("pop");
    REQUIRE (pop.size() == 2);
    CHECK (pop[0].id == 2); // the seed comes before the base progression
    CHECK (pop[0].minor);
    CHECK (pop[0].label == "i bVII");
    CHECK (pop[1].id == 1);
    CHECK_FALSE (pop[1].minor);
    CHECK (pop[1].label == "I V vi IV");
    REQUIRE (pop[1].chords.size() == 4);
    CHECK (pop[1].chords[2].degree == 9);
    CHECK (pop[1].chords[2].quality == "min");
    CHECK (pop[1].chords[2].bassDegree == -1);
    CHECK (pop[1].chords[2].beats == 4.0);

    const auto lofi = lib.loadGenre ("lofi");
    REQUIRE (lofi.size() == 1);
    CHECK (lofi[0].label == "ii9 I/3");
    CHECK (lofi[0].chords[1].bassDegree == 4);

    CHECK (lib.loadGenre ("empty").empty());
    CHECK (lib.loadGenre ("nope").empty());
}

TEST_CASE ("ProgressionLibrary opens the embedded base.db", "[data]")
{
    auto lib = pl::ProgressionLibrary::fromMemory (BinaryData::base_db, static_cast<std::size_t> (BinaryData::base_dbSize));
    const auto genres = lib.genres();
    REQUIRE_FALSE (genres.empty());

    for (const auto& g : genres)
    {
        CAPTURE (g.slug);
        CHECK (g.count > 0);
        const auto entries = lib.loadGenre (g.slug);
        REQUIRE (static_cast<int> (entries.size()) == g.count);
        for (const auto& e : entries) // spot-check the shape of every row
        {
            REQUIRE (e.chords.size() >= 3);
            REQUIRE_FALSE (e.label.empty());
            for (const auto& c : e.chords)
            {
                REQUIRE (c.degree >= 0);
                REQUIRE (c.degree < 12);
                REQUIRE (c.bassDegree < 12);
            }
        }
    }
}
