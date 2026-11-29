import sqlite3

from build_db import build_db, load_seeds
from chords import Progression

PROG = Progression("major", ((0, "maj", None), (7, "maj", None), (9, "min", None), (5, "maj", 9)))


def rows(path, sql):
    con = sqlite3.connect(path)
    try:
        return con.execute(sql).fetchall()
    finally:
        con.close()


def test_build_db_writes_everything(tmp_path):
    out = tmp_path / "sub" / "base.db"
    build_db({"lofi": [("seed", PROG)], "pop": [("base", PROG), ("base", PROG)]}, out)

    assert rows(out, "SELECT slug, name, source FROM genres ORDER BY slug") == [
        ("lofi", "Lo-fi", "base"),
        ("pop", "Pop", "base"),
    ]
    assert rows(out, "SELECT genre_slug, COUNT(*) FROM progressions GROUP BY 1 ORDER BY 1") == [
        ("lofi", 1),
        ("pop", 2),
    ]
    assert rows(out, "SELECT origin FROM progressions WHERE genre_slug='lofi'") == [("seed",)]
    assert rows(out, "SELECT position, degree, quality, bass_degree FROM chords WHERE progression_id=1") == [
        (0, 0, "maj", None),
        (1, 7, "maj", None),
        (2, 9, "min", None),
        (3, 5, "maj", 9),
    ]
    assert rows(out, "PRAGMA user_version") == [(1,)]


def test_build_db_replaces_an_existing_file(tmp_path):
    out = tmp_path / "base.db"
    build_db({"pop": [("base", PROG)]}, out)
    build_db({"jazz": [("base", PROG)]}, out)
    assert rows(out, "SELECT slug FROM genres") == [("jazz",)]


def test_load_seeds_uses_file_stem_as_slug(tmp_path):
    (tmp_path / "lofi.txt").write_text("key=C | C G Am F\nkey=Am | Am F C G\n")
    (tmp_path / "notes.md").write_text("ignored")
    seeds = load_seeds(tmp_path)
    assert list(seeds) == ["lofi"]
    assert [origin for origin, _ in seeds["lofi"]] == ["seed", "seed"]
