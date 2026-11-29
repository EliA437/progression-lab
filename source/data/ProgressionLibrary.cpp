#include "ProgressionLibrary.h"
#include "../engine/RomanNumeral.h"
#include <sqlite3.h>
#include <stdexcept>

namespace pl
{

    ProgressionLibrary::ProgressionLibrary (SQLite::Database db) : db_ (std::move (db)) {}

    ProgressionLibrary ProgressionLibrary::fromMemory (const void* data, std::size_t size)
    {
        SQLite::Database db (":memory:", SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE);
        // READONLY and no FREEONCLOSE: SQLite reads straight from `data` and never frees or changes it.
        const int rc = sqlite3_deserialize (db.getHandle(), "main", static_cast<unsigned char*> (const_cast<void*> (data)), static_cast<sqlite3_int64> (size), static_cast<sqlite3_int64> (size), SQLITE_DESERIALIZE_READONLY);
        if (rc != SQLITE_OK)
            throw std::runtime_error ("could not open embedded database");
        return ProgressionLibrary (std::move (db));
    }

    std::vector<GenreInfo> ProgressionLibrary::genres() const
    {
        SQLite::Statement q (db_,
            "SELECT g.slug, g.name, COUNT(p.id) FROM genres g"
            " LEFT JOIN progressions p ON p.genre_slug = g.slug"
            " GROUP BY g.slug ORDER BY g.rowid");
        std::vector<GenreInfo> out;
        while (q.executeStep())
            out.push_back ({ q.getColumn (0).getString(), q.getColumn (1).getString(), q.getColumn (2).getInt() });
        return out;
    }

    std::vector<LibraryEntry> ProgressionLibrary::loadGenre (const std::string& slug) const
    {
        SQLite::Statement q (db_,
            "SELECT p.id, p.mode, c.degree, c.quality, c.bass_degree, c.beats"
            " FROM progressions p JOIN chords c ON c.progression_id = p.id"
            " WHERE p.genre_slug = ?"
            " ORDER BY (p.origin = 'seed') DESC, p.id, c.position");
        q.bind (1, slug);

        std::vector<LibraryEntry> out;
        while (q.executeStep())
        {
            const int id = q.getColumn (0).getInt();
            if (out.empty() || out.back().id != id)
            {
                LibraryEntry entry;
                entry.id = id;
                entry.minor = q.getColumn (1).getString() == "minor";
                out.push_back (std::move (entry));
            }
            Chord chord;
            chord.degree = q.getColumn (2).getInt();
            chord.quality = q.getColumn (3).getString();
            chord.bassDegree = q.getColumn (4).isNull() ? -1 : q.getColumn (4).getInt();
            chord.beats = q.getColumn (5).getDouble();
            out.back().chords.push_back (std::move (chord));
        }
        for (auto& entry : out)
            entry.label = progressionLabel (entry.chords);
        return out;
    }

} // namespace pl
