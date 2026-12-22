<p align="center">
  <img src="docs/images/progressionlab-in-fl-studio.png" alt="Progression Lab running inside FL Studio next to the piano roll" width="100%">
</p>

<p align="center">
  <img src="docs/images/progressionlab-banner.png" alt="Progression Lab: genre-based chord progressions" width="100%">
</p>

[![Build & Test](https://github.com/EliA437/progression-lab/actions/workflows/build_and_test.yml/badge.svg)](https://github.com/EliA437/progression-lab/actions)

**Progression Lab** is an open-source chord progression plugin (VST3 / AU / CLAP / Standalone) built with [JUCE](https://juce.com). Browse progressions by genre, pick a key, and drag one straight into your DAW as MIDI.

> [!NOTE]
> Progression Lab is in early development and has no release yet, so you need to [build it from source](#building-from-source).

## What it does

- **Browse by genre.** Pop, rock, R&B / soul, jazz, EDM, neo-soul, lo-fi and trap.
- **Search.** By Roman numerals (`I V vi IV`) or chord names (`Am`, `Fmaj7`).
- **Pick a key.** Chord names and exported MIDI follow it.
- **See it before you use it.** A piano roll shows the notes of the selected progression.
- **Drag into your DAW.** Drag the piano roll or any row onto a track as a `.mid` clip.
- **Keep favorites.** Star progressions to collect them in the User tab.
- **Generate new ones.** In the Generate tab, make progressions in a genre's style and save the ones you like.

Planned later: audio preview, custom genres, genre blending and better voicings. See [`docs/ROADMAP.md`](docs/ROADMAP.md).

## How it works

- Chords are stored **relative to the key** (semitones above the tonic plus a chord quality), so any progression can be played in any key.
- The library is a SQLite database (`base.db`) built **offline** by a Python pipeline. Python never ships to users; the plugin itself is pure C++.
- Generation uses a **variable-order Markov model with backoff** trained on the current genre, not a neural network.
- Starred progressions live in a separate `user.db` that updates never overwrite.

## Building from source

Requires CMake 3.25+, Ninja and a C++23 compiler. Clone with submodules:

```bash
git clone --recurse-submodules https://github.com/EliA437/progression-lab.git
cd progression-lab

# configure (rerun only when CMakeLists.txt changes)
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
# build
cmake --build build
# run the tests
ctest --test-dir build --output-on-failure
```

The Standalone app is the quickest way to see the UI. On macOS the build also copies the plugin formats into `~/Library/Audio/Plug-Ins`.

## Project layout

| Folder | Contents |
| --- | --- |
| `source/` | The C++ plugin: `engine/` (chords, generator), `data/` (SQLite), `midi/` (MIDI export), `ui/` |
| `tests/`, `benchmarks/` | Catch2 tests and benchmarks |
| `pipeline/`, `data/` | Offline Python data pipeline, seed progressions and the built database |
| `docs/` | The full build plan in [`ROADMAP.md`](docs/ROADMAP.md) |

## Chord data

The progressions in `assets/base.db` are derived from [Chordonomicon](https://huggingface.co/datasets/ailsntua/Chordonomicon) by Spyridon Kantarelis, Konstantinos Thomas, Vassilis Lyberatos, Edmund Dervakos and Giorgos Stamou ([paper](https://arxiv.org/abs/2410.22046)), licensed under [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/).

Changes made: chords were simplified to a smaller set of qualities, converted to be relative to an estimated key, cut into short loops, de-duplicated, mapped to the genres above and sampled.

**The data is for non-commercial use only.** This applies to `base.db` wherever it goes, including inside a built plugin.

## Credits

Built from the [Pamplejuce](https://github.com/sudara/pamplejuce) template by Sudara Williams. Also uses [JUCE](https://github.com/juce-framework/JUCE), [SQLiteCpp](https://github.com/SRombauts/SQLiteCpp), [Catch2](https://github.com/catchorg/Catch2), [pluginval](https://github.com/Tracktion/pluginval) and [Melatonin Inspector](https://github.com/sudara/melatonin_inspector).

## License

- **Code:** Copyright (c) 2026 Eli Allen, licensed under the [GNU AGPLv3](LICENSE).
- **Chord data:** [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/), as above. The AGPL does not cover it.
- **Third-party code:** see [`THIRD_PARTY_LICENSES.md`](THIRD_PARTY_LICENSES.md).
