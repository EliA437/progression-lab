#pragma once

#include "../DragHandle.h"
#include "../data/ProgressionLibrary.h"
#include "../engine/ChordName.h"
#include "../midi/MidiExport.h"

namespace pl
{

    // One row in the library list: star, chord names in the chosen key, Roman numerals below.
    // Click the row to preview it, click the star to keep it, drag the row out to write a .mid for the DAW.
    // ListBox reuses row components, so setEntry() copies what it needs rather than keeping a pointer.
    class ProgressionRow : public DragHandle
    {
    public:
        std::function<void (const LibraryEntry&)> onSelect;
        std::function<void (const LibraryEntry&, bool newState)> onToggleStar;

        ProgressionRow()
        {
            makeFile = [this] { return writeProgressionToMidi (entry_.chords, Key { tonic_, entry_.minor }); };
            setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        }

        void setEntry (const LibraryEntry& entry, int tonic, bool stripe, bool starred, bool selected)
        {
            entry_ = entry;
            tonic_ = tonic;
            stripe_ = stripe;
            starred_ = starred;
            selected_ = selected;
            numerals_ = juce::String (entry.label);
            names_ = juce::String (chordNames (entry.chords, tonic));
            repaint();
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (selected_ ? juce::Colour (0xff25404a)
                       : hover_  ? juce::Colour (0xff2c3340)
                       : stripe_ ? juce::Colour (0xff1d2128)
                                 : juce::Colour (0xff181b21));

            // Star: filled gold when kept, outline otherwise.
            const auto star = starArea().toFloat();
            juce::Path p;
            p.addStar (star.getCentre(), 5, star.getWidth() * 0.22f, star.getWidth() * 0.5f);
            if (starred_)
            {
                g.setColour (juce::Colour (0xfff2c14e));
                g.fillPath (p);
            }
            else
            {
                g.setColour (starHover_ ? juce::Colour (0xfff2c14e) : juce::Colour (0xff5b6372));
                g.strokePath (p, juce::PathStrokeType (1.4f));
            }

            auto area = getLocalBounds().reduced (12, 6);
            area.removeFromLeft (starZoneWidth);
            auto right = area.removeFromRight (84);

            g.setColour (juce::Colour (0xff7d8696));
            g.setFont (juce::FontOptions (12.0f));
            g.drawText (entry_.minor ? "minor" : "major", right.removeFromTop (right.getHeight() / 2), juce::Justification::centredRight);
            if (hover_)
            {
                g.setColour (juce::Colour (0xff5fb4a2));
                g.drawText ("drag to DAW", right, juce::Justification::centredRight);
            }

            g.setColour (juce::Colours::white);
            g.setFont (juce::FontOptions (19.0f, juce::Font::bold));
            g.drawText (names_, area.removeFromTop (area.getHeight() / 2 + 2), juce::Justification::centredLeft);

            g.setColour (juce::Colour (0xff8a93a3));
            g.setFont (juce::FontOptions (13.0f));
            g.drawText (numerals_, area, juce::Justification::centredLeft);
        }

        void mouseEnter (const juce::MouseEvent&) override
        {
            hover_ = true;
            repaint();
        }

        void mouseExit (const juce::MouseEvent&) override
        {
            hover_ = starHover_ = false;
            repaint();
        }

        void mouseMove (const juce::MouseEvent& e) override
        {
            const bool over = starArea().contains (e.getPosition());
            if (over != starHover_)
            {
                starHover_ = over;
                repaint();
            }
        }

        void mouseDown (const juce::MouseEvent& e) override { pressedOnStar_ = starArea().contains (e.getPosition()); }

        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (!pressedOnStar_) // a drag that starts on the star must not start a MIDI drag
                DragHandle::mouseDrag (e);
        }

        void mouseUp (const juce::MouseEvent& e) override
        {
            DragHandle::mouseUp (e);
            if (e.mouseWasDraggedSinceMouseDown())
                return;

            // The callbacks may rebuild the list (and delete this row), so touch nothing afterwards.
            if (pressedOnStar_)
            {
                if (starArea().contains (e.getPosition()) && onToggleStar)
                    onToggleStar (entry_, !starred_);
            }
            else if (onSelect)
                onSelect (entry_);
        }

    private:
        static constexpr int starZoneWidth = 34;

        juce::Rectangle<int> starArea() const
        {
            return juce::Rectangle<int> (0, 0, starZoneWidth + 12, getHeight()).withSizeKeepingCentre (26, 26).withX (14);
        }

        LibraryEntry entry_;
        juce::String names_, numerals_;
        int tonic_ = 0;
        bool stripe_ = false, hover_ = false, starred_ = false, selected_ = false;
        bool starHover_ = false, pressedOnStar_ = false;
    };

} // namespace pl
