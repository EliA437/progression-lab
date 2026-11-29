-- Shared by base.db (built offline by pipeline/build_db.py) and user.db (created by the plugin).
PRAGMA user_version = 1;

CREATE TABLE genres (
  slug        TEXT PRIMARY KEY,          -- 'lofi', or a UUID for user genres
  name        TEXT NOT NULL,
  source      TEXT NOT NULL CHECK (source IN ('base','user','blend')),
  created_at  INTEGER NOT NULL
);

CREATE TABLE progressions (
  id          INTEGER PRIMARY KEY,
  genre_slug  TEXT NOT NULL,
  mode        TEXT NOT NULL CHECK (mode IN ('major','minor')),
  origin      TEXT NOT NULL CHECK (origin IN ('base','seed','sample','accepted')),
  created_at  INTEGER NOT NULL
);

CREATE TABLE chords (
  progression_id INTEGER NOT NULL REFERENCES progressions(id) ON DELETE CASCADE,
  position    INTEGER NOT NULL,
  degree      INTEGER NOT NULL,          -- 0-11, semitones above tonic
  quality     TEXT NOT NULL,
  bass_degree INTEGER,                   -- NULL = root position
  beats       REAL NOT NULL DEFAULT 4,
  PRIMARY KEY (progression_id, position)
) WITHOUT ROWID;  -- the PK is the storage order: no separate index, roughly half the size

CREATE TABLE blends (
  genre_slug  TEXT NOT NULL,
  parent_slug TEXT NOT NULL,
  weight      REAL NOT NULL
);

CREATE INDEX idx_prog_genre ON progressions(genre_slug);
