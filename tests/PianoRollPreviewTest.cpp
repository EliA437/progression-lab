#include "ui/PianoRollPreview.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE ("PianoRollPreview labels notes like FL Studio", "[ui]")
{
    CHECK (pl::PianoRollPreview::noteLabel (60) == "C5");
    CHECK (pl::PianoRollPreview::noteLabel (61) == "C#5");
    CHECK (pl::PianoRollPreview::noteLabel (48) == "C4");
    CHECK (pl::PianoRollPreview::isBlackKey (61));
    CHECK_FALSE (pl::PianoRollPreview::isBlackKey (60));
}

TEST_CASE ("PianoRollPreview range covers the notes and snaps to octaves", "[ui]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    pl::PianoRollPreview preview;
    preview.setSize (600, 240);

    preview.setProgression ({ { 0, "maj", -1, 4 }, { 7, "maj", -1, 4 } }, pl::Key { 0, false });
    CHECK (preview.getTotalBeats() == 8.0);
    CHECK (preview.getLowestNote() % 12 == 0);
    CHECK (preview.getHighestNote() % 12 == 11);
    CHECK (preview.getLowestNote() <= 48); // bass of the I chord
    CHECK (preview.getHighestNote() >= 74); // D above the G chord's 5th... 67 + 7
    CHECK (preview.getHighestNote() - preview.getLowestNote() + 1 >= 24);

    preview.clear();
    CHECK (preview.getTotalBeats() == 16.0);
}

TEST_CASE ("PianoRollPreview can be dragged out once it shows a progression", "[ui]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    pl::PianoRollPreview preview;
    CHECK_FALSE (preview.makeFile().existsAsFile());

    preview.setProgression ({ { 0, "maj", -1, 4 } }, pl::Key { 0, false });
    const auto file = preview.makeFile();
    CHECK (file.existsAsFile());
    file.deleteFile();
}
