#pragma once

#include "ProgressionLibrary.h"
#include <SQLiteCpp/SQLiteCpp.h>
#include <string>
#include <vector>

namespace pl
{

    // The user's starred and saved generated progressions, stored in user.db (never overwritten; migrated via PRAGMA user_version).
    // A star stores the chords themselves, not a base.db row id, so stars survive a base.db update.
    // No JUCE dependency. Calls are tiny, so the UI may call them from the message thread.
    class UserLibrary
    {
    public:
        // Opens (or creates) user.db at `path`; ":memory:" gives a throwaway DB for tests.
        explicit UserLibrary (const std::string& path);

        bool isStarred (const LibraryEntry& entry) const;
        void setStarred (const LibraryEntry& entry, bool starred);

        // Newest star first. `id` is the star's own row id, not a base.db id.
        std::vector<LibraryEntry> starred() const;

        // Generated progressions the user chose to save: a separate list from the stars.
        bool isSaved (const LibraryEntry& entry) const;
        void setSaved (const LibraryEntry& entry, bool saved);
        std::vector<LibraryEntry> savedGenerated() const; // newest first

    private:
        void migrate();
        bool contains (const std::string& table, const LibraryEntry& entry) const;
        void set (const std::string& table, const LibraryEntry& entry, bool present);
        std::vector<LibraryEntry> list (const std::string& table) const;

        mutable SQLite::Database db_;
    };

} // namespace pl
