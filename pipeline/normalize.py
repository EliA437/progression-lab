"""Turn raw songs into clean key-relative progressions (roadmap step 2.7).

A raw song looks like Chordonomicon's: one string with section tags,
  "<intro_1> C G <verse_1> C G Am F C G Am F <chorus_1> F C G Am"
"""

import random
import re

from chords import Progression, detect_key, parse, to_degrees

MIN_CHORDS, MAX_CHORDS, MIN_DISTINCT = 4, 8, 3
TAG = re.compile(r"^<[^>]+>$")

# main_genre labels that map straight to one of our slugs; others (country, punk, ...) are dropped.
MAIN_GENRE_MAP = {
    "pop": "pop",
    "rock": "rock",
    "soul": "rnb_soul",
    "jazz": "jazz",
    "electronic": "edm",
}

# The free-text `genres` column holds Spotify micro-genres ('lo-fi beats', 'neo soul', ...).
# A song can match several rules. Patterns run on the lower-cased text.
GENRE_RULES = [
    ("lofi", re.compile(r"lo-fi")),
    ("trap", re.compile(r"\btrap\b")),
    ("neo_soul", re.compile(r"neo soul")),
    ("edm", re.compile(r"\bedm\b|\bhouse\b|\btechno\b|\btrance\b")),
    ("rnb_soul", re.compile(r"\br&b\b|(?<!neo )\bsoul\b")),
    ("jazz", re.compile(r"\bjazz\b")),
]


def assign_genres(main_genre, genres_text):
    """Our genre slugs for one song, from its main_genre label and free-text genres (either may be None/NaN)."""
    slugs = set()
    if isinstance(main_genre, str) and main_genre in MAIN_GENRE_MAP:
        slugs.add(MAIN_GENRE_MAP[main_genre])
    if isinstance(genres_text, str):
        text = genres_text.lower()
        slugs.update(slug for slug, pattern in GENRE_RULES if pattern.search(text))
    return slugs


def split_sections(text: str):
    """'<verse_1> C G <chorus_1> F C' -> [['C','G'], ['F','C']] (tags dropped, empties skipped)."""
    sections, current = [], []
    for token in text.split():
        if TAG.match(token):
            if current:
                sections.append(current)
            current = []
        else:
            current.append(token)
    if current:
        sections.append(current)
    return sections


def collapse_repeats(items):
    """C C G G -> C G (only immediate repeats)."""
    out = []
    for x in items:
        if not out or out[-1] != x:
            out.append(x)
    return out


def extract_loop(chords):
    """Cut a section down to a 4-8 chord loop, or None if it's too short/dull.

    If the section is one short pattern played over and over, return one pass of it;
    otherwise keep the first 8 chords.
    """
    n = len(chords)
    if n < MIN_CHORDS:
        return None
    loop = chords[:MAX_CHORDS]
    for length in range(MIN_CHORDS, min(MAX_CHORDS, n) + 1):
        if all(chords[i] == chords[i % length] for i in range(n)):
            loop = chords[:length]
            break
    if len(set(loop)) < MIN_DISTINCT:
        return None
    return loop


def normalize_song(text: str, adapter=None):
    """All candidate progressions from one song, keyed to the song's detected key.

    adapter (optional) rewrites each raw token for chords.parse(); returning None drops it.
    """
    sections = []
    for symbols in split_sections(text):
        if adapter is not None:
            symbols = [t for t in (adapter(t) for t in symbols) if t is not None]
        parsed = [c for c in (parse(s) for s in symbols) if c is not None]
        parsed = collapse_repeats(parsed)
        if parsed:
            sections.append(parsed)
    if not sections:
        return []

    tonic, minor = detect_key([c for sec in sections for c in sec])
    mode = "minor" if minor else "major"
    out = []
    for sec in sections:
        loop = extract_loop(to_degrees(sec, tonic))
        if loop:
            out.append(Progression(mode, tuple(loop)))
    return out


def normalize_dataset(rows, adapter=None):
    """rows: iterable of (song_text, main_genre, genres_text). Returns {slug: [Progression, ...]}.

    Songs matching no genre are skipped before any work; exact duplicates within a genre are removed.
    """
    result = {}
    for text, main_genre, genres_text in rows:
        slugs = assign_genres(main_genre, genres_text)
        if not slugs:
            continue
        progs = normalize_song(text, adapter)
        for slug in slugs:
            seen = result.setdefault(slug, {})
            for prog in progs:
                seen.setdefault(prog, None)
    return {slug: list(progs) for slug, progs in result.items()}


def cap_per_genre(data, cap, seed=0):
    """Randomly keep at most `cap` progressions per genre (reproducible). cap=None keeps all.

    Keeps base.db small: pop and rock would otherwise be ~100k progressions each.
    """
    if cap is None:
        return data
    rng = random.Random(seed)
    return {slug: (progs if len(progs) <= cap else rng.sample(progs, cap)) for slug, progs in data.items()}
