#pragma once

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace pl
{

    // A box the user drags out of the plugin window onto a DAW track.
    // The drag must start in mouseDrag (not on a click), or hosts ignore it.
    class DragHandle : public juce::Component
    {
    public:
        // Set by the editor: writes the .mid file and returns it.
        std::function<juce::File()> makeFile;

        void paint (juce::Graphics& g) override
        {
            g.setColour (juce::Colours::darkslategrey);
            g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);
            g.setColour (juce::Colours::white);
            g.setFont (16.0f);
            g.drawFittedText ("Drag MIDI", getLocalBounds(), juce::Justification::centred, 1);
        }

        void mouseDrag (const juce::MouseEvent& e) override
        {
            // Wait for a real drag, and only start one at a time.
            if (dragging || e.getDistanceFromDragStart() < 6 || ! makeFile)
                return;

            const auto file = makeFile();
            if (! file.existsAsFile())
                return;

            dragging = true;
            juce::DragAndDropContainer::performExternalDragDropOfFiles (
                { file.getFullPathName() }, false, this, [this] { dragging = false; });
        }

        void mouseUp (const juce::MouseEvent&) override { dragging = false; }

    private:
        bool dragging = false;
    };

} // namespace pl
