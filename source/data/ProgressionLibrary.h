#pragma once

#include "../engine/Chord.h"
#include <SQLiteCpp/SQLiteCpp.h>
#include <cstddef>
#include <string>
#include <vector>

namespace pl
{

    struct GenreInfo
    {
        std::string slug; // permanent ID: "lofi"
        std::string name; // display: "Lo-fi"
        int count = 0; // progressions in this genre
    };

    struct LibraryEntry
    {
        int id = 0;
        bool minor = false; // the progression's mode, for choosing a key
        Progression chords; // key-relative
        std::string label; // "I V vi IV", precomputed for display and search
    };

    // Read-only access to a progressions database (base.db).
    // No JUCE UI code, so it can be unit-tested. Do the DB work off the audio thread.
    class ProgressionLibrary
    {
    public:
        explicit ProgressionLibrary (SQLite::Database db);

        // Opens a database that lives in memory (e.g. BinaryData::base_db).
        // `data` is not copied and must stay valid for the library's lifetime.
        static ProgressionLibrary fromMemory (const void* data, std::size_t size);

        // Tab order = insertion order in the DB. Throws SQLite::Exception on a bad DB.
        std::vector<GenreInfo> genres() const;

        // Every progression in a genre: seeds first, then the rest in DB order.
        std::vector<LibraryEntry> loadGenre (const std::string& slug) const;

    private:
        SQLite::Database db_;
    };

} // namespace pl
