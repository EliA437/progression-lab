"""Parse hand-written seed files (roadmap step 2.4).

One progression per line, key first:   key=Dm | Dm9 G13 Cmaj9 A7b9
Blank lines and lines starting with '#' are ignored.
"""

from pathlib import Path

from chords import NOTE, Progression, parse, to_degrees


def parse_key(text: str):
    """'Dm' -> (2, True); 'F#' -> (6, False); 'Bbm' -> (10, True)."""
    text = text.strip()
    minor = text.endswith("m") and text[:-1] in NOTE
    root = text[:-1] if minor else text
    if root not in NOTE:
        raise ValueError(f"bad key {text!r}")
    return NOTE[root], minor


def parse_seed_line(line: str):
    """Return a Progression, or None for blank/comment lines. Raises ValueError on bad input."""
    line = line.strip()
    if not line or line.startswith("#"):
        return None
    head, sep, body = line.partition("|")
    if not sep or not head.strip().startswith("key="):
        raise ValueError("expected 'key=<key> | <chords>'")
    tonic, minor = parse_key(head.strip()[len("key=") :])

    parsed = []
    for symbol in body.split():
        chord = parse(symbol)
        if chord is None:
            raise ValueError(f"unrecognised chord {symbol!r}")
        parsed.append(chord)
    if not parsed:
        raise ValueError("no chords")
    return Progression("minor" if minor else "major", tuple(to_degrees(parsed, tonic)))


def load_seed_file(path):
    """All progressions in a seed file; errors name the file and line."""
    path = Path(path)
    out = []
    for n, line in enumerate(path.read_text().splitlines(), start=1):
        try:
            prog = parse_seed_line(line)
        except ValueError as e:
            raise ValueError(f"{path.name}:{n}: {e}") from e
        if prog is not None:
            out.append(prog)
    return out
