"""Turn raw songs into clean key-relative progressions (roadmap step 2.7).

A raw song looks like Chordonomicon's: one string with section tags,
  "<intro_1> C G <verse_1> C G Am F C G Am F <chorus_1> F C G Am"
"""

import re

from chords import Progression, detect_key, parse, to_degrees

MIN_CHORDS, MAX_CHORDS, MIN_DISTINCT = 4, 8, 3
TAG = re.compile(r"^<[^>]+>$")

# Placeholder: map the dataset's genre labels to our slugs. Verify the real
# label values once the dataset is downloaded; unmapped labels are dropped.
DEFAULT_GENRE_MAP = {
    "pop": "pop",
    "rock": "rock",
    "soul": "rnb_soul",
    "jazz": "jazz",
    "electronic": "edm",
}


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


def normalize_song(text: str):
    """All candidate progressions from one song, keyed to the song's detected key."""
    sections = []
    for symbols in split_sections(text):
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


def normalize_dataset(rows, genre_map=None):
    """rows: iterable of (song_text, genre_label). Returns {slug: [Progression, ...]}.

    Labels not in genre_map are dropped; exact duplicates within a genre are removed.
    """
    genre_map = DEFAULT_GENRE_MAP if genre_map is None else genre_map
    result = {}
    for text, label in rows:
        slug = genre_map.get(label)
        if slug is None:
            continue
        seen = result.setdefault(slug, {})
        for prog in normalize_song(text):
            seen.setdefault(prog, None)
    return {slug: list(progs) for slug, progs in result.items()}
