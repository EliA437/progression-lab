"""Per-dataset converters: turn a source's chord spelling into what chords.parse() understands."""

import re

# Chordonomicon writes sharps with an 's' (Fs = F#, Csmin = C#m) but also has real
# 'sus' chords (Asus4), so an 's' only counts as a sharp when it isn't the start of 'sus'.
_SHARP_ROOT = re.compile(r"^([A-G])s(?!us)")
_SHARP_BASS = re.compile(r"/([A-G])s(?!us)")


def chordonomicon(token: str):
    """'Csmin' -> 'C#min', 'D/Fs' -> 'D/F#', 'Asus4' unchanged; malformed ('Cs/') -> None."""
    if token.endswith("/"):
        return None
    token = _SHARP_ROOT.sub(r"\1#", token)
    return _SHARP_BASS.sub(r"/\1#", token)
