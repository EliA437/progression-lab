"""Run the Chordonomicon parquet through normalize.py and report per-genre counts.

  python ingest_chordonomicon.py                 # full run, print counts
  python ingest_chordonomicon.py --limit 20000   # quick sample
  python ingest_chordonomicon.py --build         # also merge with seeds and write data/build/base.db
"""

import argparse
import shutil
import time
from multiprocessing import Pool
from pathlib import Path

import pandas as pd

from adapters import chordonomicon
from build_db import OUT, ROOT, build_db, load_seeds
from normalize import assign_genres, cap_per_genre, normalize_dataset

PARQUET = ROOT / "data" / "raw" / "chordonomicon" / "train.parquet"


def _work(rows):
    return normalize_dataset(rows, adapter=chordonomicon)


def load_chordonomicon(path=PARQUET, limit=None, workers=4):
    """{slug: [Progression, ...]} for every song that maps to one of our genres."""
    df = pd.read_parquet(path, columns=["chords", "main_genre", "genres"])
    keep = [bool(assign_genres(m, g)) for m, g in zip(df.main_genre, df.genres)]
    df = df[keep].drop_duplicates(subset="chords")
    if limit:
        df = df.sample(min(limit, len(df)), random_state=0)
    rows = list(zip(df.chords, df.main_genre, df.genres))
    chunks = [rows[i::workers] for i in range(workers)]
    with Pool(workers) as pool:
        parts = pool.map(_work, chunks)

    merged = {}
    for part in parts:
        for slug, progs in part.items():
            bucket = merged.setdefault(slug, {})
            for p in progs:
                bucket.setdefault(p, None)
    return {slug: list(b) for slug, b in merged.items()}, len(rows)


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--path", type=Path, default=PARQUET)
    ap.add_argument("--limit", type=int)
    ap.add_argument("--build", action="store_true")
    ap.add_argument("--install", action="store_true", help="with --build: copy base.db and schema.sql into assets/ for embedding")
    ap.add_argument("--cap", type=int, default=5000, help="max Chordonomicon progressions per genre in base.db")
    args = ap.parse_args()

    t = time.time()
    data, n_songs = load_chordonomicon(args.path, args.limit)
    print(f"{n_songs} songs with a genre -> done in {time.time() - t:.0f}s")
    for slug, progs in sorted(data.items()):
        print(f"  {slug:10s} {len(progs):7d} progressions")

    if args.build:
        capped = cap_per_genre(data, args.cap)
        merged = {slug: [("base", p) for p in progs] for slug, progs in capped.items()}
        for slug, entries in load_seeds().items():
            merged.setdefault(slug, []).extend(entries)
        build_db(merged, OUT)
        print(f"Wrote {OUT} ({OUT.stat().st_size / 1e6:.1f} MB)")
        if args.install:
            for src in (OUT, ROOT / "data" / "schema.sql"):
                shutil.copy(src, ROOT / "assets" / src.name)
            print("Copied base.db and schema.sql into assets/")
