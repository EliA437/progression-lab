import pytest

from chords import Progression
from seeds import load_seed_file, parse_key, parse_seed_line


def test_parse_key():
    assert parse_key("C") == (0, False)
    assert parse_key("Dm") == (2, True)
    assert parse_key("F#") == (6, False)
    assert parse_key("Bbm") == (10, True)
    with pytest.raises(ValueError):
        parse_key("H")


def test_parse_seed_line_is_key_relative():
    prog = parse_seed_line("key=C | C G Am F")
    assert prog == Progression("major", ((0, "maj", None), (7, "maj", None), (9, "min", None), (5, "maj", None)))
    # Same progression in another key gives identical degrees.
    assert parse_seed_line("key=D | D A Bm G") == prog


def test_parse_seed_line_minor_and_extensions():
    prog = parse_seed_line("key=Dm | Dm9 G13 Cmaj9 A7b9")
    assert prog.mode == "minor"
    assert prog.chords == ((0, "min9", None), (5, "13", None), (10, "maj9", None), (7, "7", None))


def test_slash_chords_become_bass_degrees():
    prog = parse_seed_line("key=C | C/E F")
    assert prog.chords[0] == (0, "maj", 4)


@pytest.mark.parametrize("line", ["", "   ", "# a comment"])
def test_blank_and_comment_lines_are_skipped(line):
    assert parse_seed_line(line) is None


@pytest.mark.parametrize("line", ["C G Am F", "key=C |", "key=C | C Q G", "key=Z | C G"])
def test_bad_lines_raise(line):
    with pytest.raises(ValueError):
        parse_seed_line(line)


def test_load_seed_file_reports_line_numbers(tmp_path):
    f = tmp_path / "lofi.txt"
    f.write_text("# header\nkey=C | C G Am F\n\nkey=C | C Q\n")
    with pytest.raises(ValueError, match=r"lofi\.txt:4"):
        load_seed_file(f)
    f.write_text("# header\nkey=C | C G Am F\n\nkey=Am | Am F C G\n")
    assert len(load_seed_file(f)) == 2
