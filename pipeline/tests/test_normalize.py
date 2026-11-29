from chords import Progression
from normalize import (
    collapse_repeats,
    extract_loop,
    normalize_dataset,
    normalize_song,
    split_sections,
)

C_PROG = ((0, "maj", None), (7, "maj", None), (9, "min", None), (5, "maj", None))


def test_split_sections_drops_tags_and_empties():
    text = "<intro_1> <verse_1> C G Am F <chorus_1> F C"
    assert split_sections(text) == [["C", "G", "Am", "F"], ["F", "C"]]
    assert split_sections("C G") == [["C", "G"]]
    assert split_sections("") == []


def test_collapse_repeats_only_immediate():
    assert collapse_repeats(list("CCGGC")) == list("CGC")
    assert collapse_repeats([]) == []


def test_extract_loop():
    assert extract_loop(list("ABCDABCD")) == list("ABCD")  # one pass of a repeating loop
    assert extract_loop(list("ABCDEFGHIJ")) == list("ABCDEFGH")  # long, non-repeating: first 8
    assert extract_loop(list("ABC")) is None  # too short
    assert extract_loop(list("ABAB")) is None  # only 2 distinct chords


def test_normalize_song_converts_to_degrees_in_any_key():
    in_c = normalize_song("<verse_1> C C G G Am F C G Am F")
    in_d = normalize_song("<verse_1> D A Bm G D A Bm G")
    assert in_c == in_d == [Progression("major", C_PROG)]


def test_normalize_song_drops_junk_and_short_sections():
    text = "<intro_1> C G <verse_1> N C G Am F <outro_1> C"
    assert normalize_song(text) == [Progression("major", C_PROG)]
    assert normalize_song("") == []
    assert normalize_song("<verse_1> N N") == []


def test_normalize_dataset_maps_genres_and_dedupes():
    song = "<verse_1> C G Am F"
    rows = [(song, "pop"), (song, "pop"), ("<verse_1> D A Bm G", "pop"), (song, "polka"), (song, "soul")]
    result = normalize_dataset(rows)
    assert set(result) == {"pop", "rnb_soul"}  # 'polka' isn't mapped
    assert result["pop"] == [Progression("major", C_PROG)]  # duplicates, even transposed ones, removed
    assert len(result["rnb_soul"]) == 1
