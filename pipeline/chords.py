"""Chord symbol parsing and key detection (roadmap steps 2.5 and 2.6).

Chords are (root_pitch_class, quality, bass_pitch_class_or_None). Qualities are
collapsed to a small canonical set so the Markov model sees few distinct tokens.
"""

import re
from dataclasses import dataclass

NOTE = {
    "C": 0, "C#": 1, "Db": 1, "D": 2, "D#": 3, "Eb": 3, "E": 4, "E#": 5, "Fb": 4,
    "F": 5, "F#": 6, "Gb": 6, "G": 7, "G#": 8, "Ab": 8, "A": 9, "A#": 10,
    "Bb": 10, "B": 11, "B#": 0, "Cb": 11,
}  # fmt: skip

# Order matters: first matching prefix wins, so longer spellings come first.
QUALITY = [
    ("m7b5", "m7b5"), ("min7b5", "m7b5"), ("ø", "m7b5"),
    ("dim7", "dim7"), ("o7", "dim7"), ("dim", "dim"), ("o", "dim"),
    ("aug", "aug"), ("+", "aug"),
    ("maj13", "maj9"), ("maj11", "maj9"), ("maj9", "maj9"), ("maj7", "maj7"),
    ("M9", "maj9"), ("M7", "maj7"), ("maj", "maj"),
    ("min13", "min9"), ("min11", "min9"), ("min9", "min9"), ("m13", "min9"),
    ("m11", "min9"), ("m9", "min9"), ("min7", "min7"), ("m7", "min7"),
    ("min6", "min"), ("m6", "min"), ("min", "min"), ("m", "min"),
    ("sus2", "sus2"), ("sus4", "sus4"), ("sus", "sus4"),
    ("13", "13"), ("11", "11"), ("9", "9"), ("7", "7"),
    ("", "maj"),
]  # fmt: skip

SYM = re.compile(r"^([A-G][#b]?)([^/]*)(?:/([A-G][#b]?))?$")


def parse(symbol: str):
    """'Dm9' -> (2, 'min9', None); 'C/E' -> (0, 'maj', 4); junk or 'N' -> None."""
    m = SYM.match(symbol.strip())
    if not m:
        return None
    root, rest, bass = m.groups()
    quality = next(q for spelling, q in QUALITY if rest.startswith(spelling))
    return NOTE[root], quality, (NOTE[bass] if bass else None)


MAJOR = {0, 2, 4, 5, 7, 9, 11}
MINOR = {0, 2, 3, 5, 7, 8, 10}
_MINOR_THIRD = ("min", "m7b5", "dim")


def detect_key(chords):
    """Best-fitting (tonic, minor) for a list of parsed chords.

    Scores all 24 keys by how many chord tones fall in the scale, weighting the
    first and last chord double, plus a bonus for chords rooted on the tonic.
    """
    if not chords:
        raise ValueError("detect_key needs at least one chord")
    best = (float("-inf"), 0, False)  # (score, tonic, minor)
    for tonic in range(12):
        for minor, scale in ((False, MAJOR), (True, MINOR)):
            score = 0.0
            for i, (root, quality, _) in enumerate(chords):
                w = 2.0 if i in (0, len(chords) - 1) else 1.0
                third = 3 if quality.startswith(_MINOR_THIRD) else 4
                tones = [(root + iv) % 12 for iv in (0, third, 7)]
                score += w * sum(((t - tonic) % 12) in scale for t in tones)
                if (root - tonic) % 12 == 0:
                    score += w
            if score > best[0]:
                best = (score, tonic, minor)
    return best[1], best[2]


def to_degrees(chords, tonic):
    """Re-express parsed chords relative to the tonic: (degree, quality, bass_degree|None)."""
    return [
        (
            (root - tonic) % 12,
            quality,
            None if bass is None else (bass - tonic) % 12,
        )
        for root, quality, bass in chords
    ]


@dataclass(frozen=True)
class Progression:
    """A key-relative progression: mode is 'major' or 'minor'; chords are
    (degree, quality, bass_degree | None) tuples."""

    mode: str
    chords: tuple
