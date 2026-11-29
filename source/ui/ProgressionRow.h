#pragma once

#include "../DragHandle.h"
#include "../data/ProgressionLibrary.h"
#include "../engine/ChordName.h"
#include "../midi/MidiExport.h"

namespace pl
{

    // One row in the library list: chord names in the chosen key, Roman numerals below.
    // The whole row is a drag source (DragHandle): dragging it out writes a .mid and hands it to the DAW.
    // ListBox reuses row components, so setEntry() copies what it needs rather than keeping a pointer.
    class ProgressionRow : public DragHandle
    {
    public:
        ProgressionRow()
        {
            makeFile = [this] { return writeProgressionToMidi (chords_, Key { tonic_, minor_ }); };
            setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        }

        void setEntry (const LibraryEntry& entry, int tonic, bool stripe)
        {
            chords_ = entry.chords;
            minor_ = entry.minor;
            tonic_ = tonic;
            stripe_ = stripe;
            numerals_ = juce::String (entry.label);
            names_ = juce::String (chordNames (entry.chords, tonic));
            repaint();
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (hover_ ? juce::Colour (0xff2c3340) : stripe_ ? juce::Colour (0xff1d2128)
                                                                    : juce::Colour (0xff181b21));

            auto area = getLocalBounds().reduced (16, 6);
            auto right = area.removeFromRight (84);

            g.setColour (juce::Colour (0xff7d8696));
            g.setFont (juce::FontOptions (12.0f));
            g.drawText (minor_ ? "minor" : "major", right.removeFromTop (right.getHeight() / 2), juce::Justification::centredRight);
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
            hover_ = false;
            repaint();
        }

    private:
        Progression chords_;
        juce::String names_, numerals_;
        int tonic_ = 0;
        bool minor_ = false, stripe_ = false, hover_ = false;
    };

} // namespace pl
