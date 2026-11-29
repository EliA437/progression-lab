#include "UserLibrary.h"
#include "../engine/RomanNumeral.h"
#include <chrono>
#include <sqlite3.h>
#include <sstream>

namespace pl
{

    namespace
    {
        // "0:maj:-1:4;7:maj:-1:4" - stable, so the same progression always maps to the same row.
        std::string encode (const Progression& chords)
        {
            std::ostringstream out;
            for (const auto& c : chords)
                out << c.degree << ':' << c.quality << ':' << c.bassDegree << ':' << c.beats << ';';
            return out.str();
        }

        Progression decode (const std::string& text)
        {
            Progression out;
            std::istringstream in (text);
            std::string part;
            while (std::getline (in, part, ';'))
            {
                std::istringstream fields (part);
                std::string degree, quality, bass, beats;
                if (!std::getline (fields, degree, ':') || !std::getline (fields, quality, ':')
                    || !std::getline (fields, bass, ':') || !std::getline (fields, beats, ':'))
                    continue;
                Chord c;
                c.degree = std::stoi (degree);
                c.quality = quality;
                c.bassDegree = std::stoi (bass);
                c.beats = std::stod (beats);
                out.push_back (std::move (c));
            }
            return out;
        }

        const char* modeName (bool minor) { return minor ? "minor" : "major"; }
    }

    UserLibrary::UserLibrary (const std::string& path)
        : db_ (path, SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE, 2000) // wait up to 2 s if another plugin instance has it locked
    {
        migrate();
    }

    void UserLibrary::migrate()
    {
        const int version = db_.execAndGet ("PRAGMA user_version").getInt();
        if (version < 1)
        {
            SQLite::Transaction t (db_);
            db_.exec ("CREATE TABLE stars ("
                      " id INTEGER PRIMARY KEY,"
                      " mode TEXT NOT NULL,"
                      " chords TEXT NOT NULL,"
                      " created_at INTEGER NOT NULL,"
                      " UNIQUE (mode, chords))");
            db_.exec ("PRAGMA user_version = 1");
            t.commit();
        }
        // Future schema changes: add `if (version < 2) { ... }` blocks here.
    }

    bool UserLibrary::isStarred (const LibraryEntry& entry) const
    {
        SQLite::Statement q (db_, "SELECT 1 FROM stars WHERE mode = ? AND chords = ?");
        q.bind (1, modeName (entry.minor));
        q.bind (2, encode (entry.chords));
        return q.executeStep();
    }

    void UserLibrary::setStarred (const LibraryEntry& entry, bool starred)
    {
        if (starred)
        {
            SQLite::Statement q (db_, "INSERT OR IGNORE INTO stars (mode, chords, created_at) VALUES (?, ?, ?)");
            q.bind (1, modeName (entry.minor));
            q.bind (2, encode (entry.chords));
            q.bind (3, static_cast<sqlite3_int64> (std::chrono::duration_cast<std::chrono::milliseconds> (std::chrono::system_clock::now().time_since_epoch()).count()));
            q.exec();
        }
        else
        {
            SQLite::Statement q (db_, "DELETE FROM stars WHERE mode = ? AND chords = ?");
            q.bind (1, modeName (entry.minor));
            q.bind (2, encode (entry.chords));
            q.exec();
        }
    }

    std::vector<LibraryEntry> UserLibrary::starred() const
    {
        SQLite::Statement q (db_, "SELECT id, mode, chords FROM stars ORDER BY created_at DESC, id DESC");
        std::vector<LibraryEntry> out;
        while (q.executeStep())
        {
            LibraryEntry e;
            e.id = q.getColumn (0).getInt();
            e.minor = q.getColumn (1).getString() == "minor";
            e.chords = decode (q.getColumn (2).getString());
            e.label = progressionLabel (e.chords);
            out.push_back (std::move (e));
        }
        return out;
    }

} // namespace pl
