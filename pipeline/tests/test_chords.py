import pytest
from chords import detect_key, parse, to_degrees


@pytest.mark.parametrize(
    "symbol,expected",
    [
        ("C", (0, "maj", None)),
        ("Cmaj", (0, "maj", None)),
        ("Cmaj7", (0, "maj7", None)),
        ("CM7", (0, "maj7", None)),
        ("Cmaj9", (0, "maj9", None)),
        ("Cm", (0, "min", None)),
        ("Cmin", (0, "min", None)),
        ("Cm7", (0, "min7", None)),
        ("Cmin7", (0, "min7", None)),
        ("Dm9", (2, "min9", None)),
        ("Dm11", (2, "min9", None)),
        ("Cm6", (0, "min", None)),
        ("C7", (0, "7", None)),
        ("G7", (7, "7", None)),
        ("G9", (7, "9", None)),
        ("G13", (7, "13", None)),
        ("C11", (0, "11", None)),
        ("A7b9", (9, "7", None)),  # altered extensions collapse to the base 7
        ("E7#9", (4, "7", None)),
        ("Bm7b5", (11, "m7b5", None)),
        ("Bø", (11, "m7b5", None)),
        ("Cdim", (0, "dim", None)),
        ("Cdim7", (0, "dim7", None)),
        ("Caug", (0, "aug", None)),
        ("C+", (0, "aug", None)),
        ("Csus2", (0, "sus2", None)),
        ("Csus4", (0, "sus4", None)),
        ("Csus", (0, "sus4", None)),
        ("F#m", (6, "min", None)),
        ("Bbmaj7", (10, "maj7", None)),
        ("Ebm7", (3, "min7", None)),
        ("C/E", (0, "maj", 4)),
        ("Am7/G", (9, "min7", 7)),
        ("D/F#", (2, "maj", 6)),
        ("  Am  ", (9, "min", None)),
    ],
)
def test_parse(symbol, expected):
    assert parse(symbol) == expected


@pytest.mark.parametrize("symbol", ["N", "", "X", "H7", "C/", "x"])
def test_parse_rejects_non_chords(symbol):
    assert parse(symbol) is None


def prog(*symbols):
    return [parse(s) for s in symbols]


def test_detect_key_major():
    assert detect_key(prog("C", "G", "Am", "F")) == (0, False)
    assert detect_key(prog("G", "D", "Em", "C")) == (7, False)


def test_detect_key_minor():
    assert detect_key(prog("Am", "F", "C", "E")) == (9, True)


def test_detect_key_whole_song():
    # A full ii-V-I song in C with a pivot to A7: enough context to settle on C.
    song = prog("Cmaj7", "Am7", "Dm7", "G7", "Cmaj7", "Em7", "A7", "Dm7", "G7", "Cmaj7")
    assert detect_key(song) == (0, False)


def test_detect_key_rejects_empty_input():
    with pytest.raises(ValueError):
        detect_key([])


def test_to_degrees():
    chords = prog("C", "G", "Am", "F/A")
    assert to_degrees(chords, 0) == [
        (0, "maj", None),
        (7, "maj", None),
        (9, "min", None),
        (5, "maj", 9),
    ]
    # Same progression transposed up a whole step maps to identical degrees.
    up = prog("D", "A", "Bm", "G/B")
    assert to_degrees(up, 2) == to_degrees(chords, 0)
