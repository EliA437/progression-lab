import pytest

from adapters import chordonomicon
from chords import parse


@pytest.mark.parametrize(
    "raw,fixed",
    [
        ("Fs", "F#"),
        ("Csmin", "C#min"),
        ("Gsmin7", "G#min7"),
        ("As", "A#"),
        ("Fssus4", "F#sus4"),  # F# sus4, not 'Fs' + 'sus4' misread
        ("D/Fs", "D/F#"),
        ("Dsmin/As", "D#min/A#"),
        ("Asus4", "Asus4"),  # a real sus chord keeps its 's'
        ("Dsus2", "Dsus2"),
        ("Bb", "Bb"),
        ("Amin7", "Amin7"),
    ],
)
def test_chordonomicon_sharps(raw, fixed):
    assert chordonomicon(raw) == fixed


@pytest.mark.parametrize("raw", ["Cs/", "A/", "Gsmin/"])
def test_chordonomicon_drops_malformed_slash_chords(raw):
    assert chordonomicon(raw) is None


def test_adapted_tokens_parse_to_the_right_chords():
    assert parse(chordonomicon("Csmin")) == (1, "min", None)
    assert parse(chordonomicon("Fs")) == (6, "maj", None)
    assert parse(chordonomicon("D/Fs")) == (2, "maj", 6)
    assert parse(chordonomicon("Asus4")) == (9, "sus4", None)
