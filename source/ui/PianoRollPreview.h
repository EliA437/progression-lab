#pragma once

#include "../DragHandle.h"
#include "../engine/ChordName.h"
#include "../engine/ChordNotes.h"
#include "../midi/MidiExport.h"
#include <algorithm>
#include <cmath>
#include <juce_gui_basics/juce_gui_basics.h>

namespace pl
{

    // Read-only piano roll that can be dragged into the DAW as MIDI, styled after FL Studio's: a labelled keyboard on the left,
    // a beat/bar grid, and the selected progression drawn as note blocks.
    // Notes come from chordToNotes(), so this shows exactly what gets written to the MIDI file.
    class PianoRollPreview : public DragHandle
    {
    public:
        PianoRollPreview()
        {
            makeFile = [this] { return chords_.empty() ? juce::File() : writeProgressionToMidi (chords_, key_); };
        }

        void setProgression (const Progression& chords, const Key& key)
        {
            chords_ = chords;
            key_ = key;
            computeLayout();
            setMouseCursor (chords_.empty() ? juce::MouseCursor::NormalCursor : juce::MouseCursor::DraggingHandCursor);
            repaint();
        }

        void clear()
        {
            chords_.clear();
            computeLayout();
            setMouseCursor (juce::MouseCursor::NormalCursor);
            repaint();
        }

        // Exposed for tests.
        int getLowestNote() const { return lowNote_; }
        int getHighestNote() const { return highNote_; }
        double getTotalBeats() const { return totalBeats_; }

        // FL Studio names middle C (MIDI 60) "C5", so we do too.
        static juce::String noteLabel (int midiNote)
        {
            static const char* const names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
            return juce::String (names[midiNote % 12]) + juce::String (midiNote / 12);
        }

        static bool isBlackKey (int midiNote)
        {
            const int pc = midiNote % 12;
            return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
        }

        void paint (juce::Graphics& g) override
        {
            const auto bounds = getLocalBounds();
            g.fillAll (juce::Colour (0xff1a1d23));

            const auto ruler = bounds.withTrimmedTop (headerHeight).withTrimmedLeft (keyboardWidth).removeFromTop (rulerHeight);
            const auto grid = gridArea();
            const int numRows = highNote_ - lowNote_ + 1;
            const float rowH = static_cast<float> (grid.getHeight()) / static_cast<float> (numRows);

            // Rows: black-key rows are darker, like FL's piano roll.
            for (int note = lowNote_; note <= highNote_; ++note)
            {
                const float y = rowY (note, grid, rowH);
                g.setColour (isBlackKey (note) ? juce::Colour (0xff1a1d23) : juce::Colour (0xff22262e));
                g.fillRect (static_cast<float> (grid.getX()), y, static_cast<float> (grid.getWidth()), rowH);
                if (note % 12 == 0) // line under each C
                {
                    g.setColour (juce::Colour (0xff3a404c));
                    g.fillRect (static_cast<float> (grid.getX()), y + rowH - 0.5f, static_cast<float> (grid.getWidth()), 1.0f);
                }
            }

            // Beat and bar lines.
            const float beatW = static_cast<float> (grid.getWidth()) / static_cast<float> (totalBeats_);
            for (int beat = 0; beat <= static_cast<int> (std::ceil (totalBeats_)); ++beat)
            {
                const float x = static_cast<float> (grid.getX()) + static_cast<float> (beat) * beatW;
                const bool bar = beat % 4 == 0;
                g.setColour (bar ? juce::Colour (0xff4a5160) : juce::Colour (0xff2c313b));
                g.fillRect (x - 0.5f, static_cast<float> (ruler.getY()), 1.0f, static_cast<float> (grid.getBottom() - ruler.getY()));
                if (bar && beat < totalBeats_)
                {
                    g.setColour (juce::Colour (0xff7d8696));
                    g.setFont (juce::FontOptions (11.0f));
                    g.drawText (juce::String (beat / 4 + 1), juce::Rectangle<float> (x + 3, static_cast<float> (ruler.getY()), 24.0f, 12.0f), juce::Justification::centredLeft);
                }
            }

            // Note blocks and chord names.
            double beat = 0.0;
            for (const auto& chord : chords_)
            {
                const float x0 = static_cast<float> (grid.getX()) + static_cast<float> (beat) * beatW;
                const float w = static_cast<float> (chord.beats) * beatW;

                g.setColour (juce::Colours::white);
                g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
                g.drawText (chordName (chord, key_.tonic), juce::Rectangle<float> (x0 + 4, static_cast<float> (ruler.getY()) + 10, w - 8, static_cast<float> (rulerHeight) - 10), juce::Justification::centredLeft);

                const auto notes = chordToNotes (chord, key_);
                for (std::size_t i = 0; i < notes.size(); ++i)
                {
                    const float y = rowY (notes[i], grid, rowH);
                    const auto block = juce::Rectangle<float> (x0 + 1.5f, y + 0.5f, w - 3.0f, std::max (rowH - 1.0f, 2.0f));
                    g.setColour (i == 0 ? juce::Colour (0xff3f7f8c) : juce::Colour (0xff5fb4a2)); // bass note is a darker teal
                    g.fillRoundedRectangle (block, 2.0f);
                    g.setColour (juce::Colour (0x40ffffff));
                    g.drawRoundedRectangle (block, 2.0f, 1.0f);
                }
                beat += chord.beats;
            }

            if (chords_.empty())
            {
                g.setColour (juce::Colour (0xff7d8696));
                g.setFont (juce::FontOptions (15.0f));
                g.drawText ("Click a progression to preview it, then drag it into your DAW", grid, juce::Justification::centred);
            }

            drawKeyboard (g, rowH, grid);
            drawHeader (g);
        }

        void mouseEnter (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }

        void resized() override { repaint(); }

    private:
        static constexpr int keyboardWidth = 64;
        static constexpr int headerHeight = 26;
        static constexpr int rulerHeight = 30;

        juce::Rectangle<int> gridArea() const
        {
            return getLocalBounds().withTrimmedLeft (keyboardWidth).withTrimmedTop (headerHeight + rulerHeight);
        }

        float rowY (int note, const juce::Rectangle<int>& grid, float rowH) const
        {
            return static_cast<float> (grid.getY()) + static_cast<float> (highNote_ - note) * rowH;
        }

        // Fit the visible range to the notes, padded and snapped out to whole octaves
        // (min two octaves), so the keyboard always starts and ends on a C.
        void computeLayout()
        {
            int lo = 60, hi = 71;
            totalBeats_ = 0.0;
            bool any = false;
            for (const auto& chord : chords_)
            {
                totalBeats_ += chord.beats;
                for (int n : chordToNotes (chord, key_))
                {
                    lo = any ? std::min (lo, n) : n;
                    hi = any ? std::max (hi, n) : n;
                    any = true;
                }
            }
            if (totalBeats_ <= 0.0)
                totalBeats_ = 16.0; // empty state: draw a four-bar grid

            lowNote_ = (lo / 12) * 12;
            highNote_ = (hi / 12) * 12 + 11;
            if (highNote_ - lowNote_ + 1 < 24)
                highNote_ = lowNote_ + 23;
        }

        void drawHeader (juce::Graphics& g) const
        {
            auto header = getLocalBounds().removeFromTop (headerHeight);
            g.setColour (juce::Colour (0xff14161b));
            g.fillRect (header);
            g.setColour (juce::Colour (0xff7d8696));
            g.setFont (juce::FontOptions (12.0f));
            g.drawText ("Preview", header.reduced (10, 0), juce::Justification::centredLeft);

            if (chords_.empty())
                return;

            const bool hover = isMouseOver();
            const auto pill = header.removeFromRight (210).reduced (6, 3).toFloat();
            g.setColour (hover ? juce::Colour (0xff5fb4a2) : juce::Colour (0xff3f7f8c));
            g.fillRoundedRectangle (pill, 5.0f);
            g.setColour (juce::Colours::white);
            g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
            g.drawText ("Click and drag into your DAW", pill, juce::Justification::centred);
            if (hover)
            {
                g.setColour (juce::Colour (0xff5fb4a2));
                g.drawRect (getLocalBounds(), 2);
            }
        }

        void drawKeyboard (juce::Graphics& g, float rowH, const juce::Rectangle<int>& grid) const
        {
            const float w = static_cast<float> (keyboardWidth);
            g.setColour (juce::Colour (0xff14161b));
            g.fillRect (0.0f, 0.0f, w, static_cast<float> (getHeight()));

            const bool labelAll = rowH >= 11.0f;
            for (int note = lowNote_; note <= highNote_; ++note)
            {
                const float y = rowY (note, grid, rowH);
                const auto key = juce::Rectangle<float> (0.0f, y, isBlackKey (note) ? w * 0.62f : w - 1.0f, rowH);

                g.setColour (isBlackKey (note) ? juce::Colour (0xff2a2d34) : juce::Colour (0xffe6e8ec));
                g.fillRect (key);
                g.setColour (juce::Colour (0xff14161b));
                g.drawRect (key, 0.5f);

                const bool isC = note % 12 == 0;
                if (!isBlackKey (note) && (isC || labelAll))
                {
                    g.setColour (isC ? juce::Colour (0xff14161b) : juce::Colour (0xff6a717e));
                    g.setFont (juce::FontOptions (std::min (11.0f, std::max (rowH, 9.0f)), isC ? juce::Font::bold : juce::Font::plain));
                    g.drawText (noteLabel (note), key.withTrimmedRight (4), juce::Justification::centredRight);
                }
            }
        }

        Progression chords_;
        Key key_;
        int lowNote_ = 48, highNote_ = 71;
        double totalBeats_ = 16.0;
    };

} // namespace pl
