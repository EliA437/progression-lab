from adapters import chordonomicon
from chords import Progression
from normalize import (
    assign_genres,
    cap_per_genre,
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


def test_normalize_song_with_adapter():
    # Chordonomicon spells F# as Fs; without the adapter this would be misread.
    text = "<verse_1> Fs Cs Dsmin B"
    (prog,) = normalize_song(text, adapter=chordonomicon)
    assert prog == Progression("major", ((0, "maj", None), (7, "maj", None), (9, "min", None), (5, "maj", None)))


def test_assign_genres():
    assert assign_genres("pop", None) == {"pop"}
    assert assign_genres("soul", "'neo soul'") == {"rnb_soul", "neo_soul"}
    assert assign_genres(None, "'neo soul' 'lo-fi beats'") == {"neo_soul", "lofi"}  # neo soul isn't rnb_soul
    assert assign_genres(None, "'chicago soul' 'r&b'") == {"rnb_soul"}
    assert assign_genres(None, "'deep house' 'trap latino'") == {"edm", "trap"}
    assert assign_genres("country", "'dansband'") == set()
    assert assign_genres(float("nan"), float("nan")) == set()  # missing values from pandas


def test_normalize_dataset_assigns_genres_and_dedupes():
    song = "<verse_1> C G Am F"
    rows = [
        (song, "pop", None),
        (song, "pop", None),
        ("<verse_1> D A Bm G", "pop", None),  # same progression transposed: a duplicate
        (song, "country", None),  # unmapped: skipped
        (song, None, "'neo soul' 'lo-fi beats'"),  # lands in two genres
    ]
    result = normalize_dataset(rows)
    assert set(result) == {"pop", "neo_soul", "lofi"}
    assert result["pop"] == [Progression("major", C_PROG)]
    assert result["lofi"] == result["neo_soul"] == [Progression("major", C_PROG)]


def test_cap_per_genre_is_reproducible_and_leaves_small_genres_alone():
    data = {"pop": list(range(100)), "jazz": list(range(3))}
    capped = cap_per_genre(data, 10)
    assert len(capped["pop"]) == 10 and set(capped["pop"]) <= set(range(100))
    assert capped["jazz"] == [0, 1, 2]
    assert capped == cap_per_genre(data, 10)  # same seed, same sample
    assert cap_per_genre(data, None) is data
