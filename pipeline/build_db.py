"""Build data/build/base.db from seeds (and, later, normalized datasets). Roadmap step 2.8."""

import sqlite3
import time
from pathlib import Path

from seeds import load_seed_file

ROOT = Path(__file__).resolve().parent.parent
SCHEMA = ROOT / "data" / "schema.sql"
SEEDS_DIR = ROOT / "data" / "seeds"
OUT = ROOT / "data" / "build" / "base.db"

GENRE_NAMES = {
    "pop": "Pop",
    "rock": "Rock",
    "rnb_soul": "R&B / Soul",
    "jazz": "Jazz",
    "edm": "EDM",
    "neo_soul": "Neo-Soul",
    "lofi": "Lo-fi",
    "trap": "Trap",
}


def build_db(progressions, out_path, schema_path=SCHEMA, genre_names=None):
    """progressions: {slug: [(origin, Progression), ...]}; origin is 'seed' or 'base'.

    Replaces out_path. Everything is inserted in one transaction, then VACUUMed.
    """
    names = GENRE_NAMES if genre_names is None else genre_names
    out_path = Path(out_path)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.unlink(missing_ok=True)
    now = int(time.time())

    con = sqlite3.connect(out_path)
    try:
        con.executescript(Path(schema_path).read_text())  # also sets user_version
        with con:  # one transaction
            order = list(names)  # GENRE_NAMES order = tab order in the plugin
            for slug, entries in sorted(progressions.items(), key=lambda kv: (order.index(kv[0]) if kv[0] in order else len(order), kv[0])):
                con.execute(
                    "INSERT INTO genres (slug, name, source, created_at) VALUES (?, ?, 'base', ?)",
                    (slug, names.get(slug, slug), now),
                )
                for origin, prog in entries:
                    pid = con.execute(
                        "INSERT INTO progressions (genre_slug, mode, origin, created_at)"
                        " VALUES (?, ?, ?, ?)",
                        (slug, prog.mode, origin, now),
                    ).lastrowid
                    con.executemany(
                        "INSERT INTO chords (progression_id, position, degree, quality, bass_degree)"
                        " VALUES (?, ?, ?, ?, ?)",
                        [(pid, i, d, q, b) for i, (d, q, b) in enumerate(prog.chords)],
                    )
        con.execute("VACUUM")
    finally:
        con.close()


def load_seeds(seeds_dir=SEEDS_DIR):
    """{slug: [('seed', Progression), ...]} with the slug taken from each file name."""
    return {
        f.stem: [("seed", p) for p in load_seed_file(f)] for f in sorted(Path(seeds_dir).glob("*.txt"))
    }


if __name__ == "__main__":
    data = load_seeds()
    build_db(data, OUT)
    total = sum(len(v) for v in data.values())
    print(f"Wrote {OUT} ({total} progressions, {len(data)} genres, {OUT.stat().st_size} bytes)")
