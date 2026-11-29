#include "DragHandle.h"
#include <PluginEditor.h>
#include <PluginProcessor.h>

#include <catch2/catch_test_macros.hpp>

namespace
{
    // A synthetic mouse-drag event whose distance from the press point is `distance` px.
    juce::MouseEvent dragEvent (juce::Component& c, float distance)
    {
        auto source = juce::Desktop::getInstance().getMainMouseSource();
        const auto now = juce::Time::getCurrentTime();
        return { source, juce::Point<float> { distance, 0.0f }, juce::ModifierKeys(), 1.0f,
            0.0f, 0.0f, 0.0f, 0.0f, &c, &c, now, juce::Point<float> {}, now, 1, true };
    }
}

TEST_CASE ("DragHandle only builds a file after a real drag", "[ui]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    pl::DragHandle handle;
    handle.setSize (100, 50);

    int calls = 0;
    // Returns a file that doesn't exist, so the handle never starts a real OS drag.
    handle.makeFile = [&calls] {
        ++calls;
        return juce::File();
    };

    SECTION ("a tiny movement is ignored")
    {
        handle.mouseDrag (dragEvent (handle, 2.0f));
        CHECK (calls == 0);
    }

    SECTION ("a drag past the threshold asks for the file")
    {
        handle.mouseDrag (dragEvent (handle, 20.0f));
        CHECK (calls == 1);
    }

    SECTION ("a missing file doesn't latch the drag state")
    {
        handle.mouseDrag (dragEvent (handle, 20.0f));
        handle.mouseDrag (dragEvent (handle, 25.0f));
        CHECK (calls == 2); // still free to try again
    }

    SECTION ("no makeFile callback is safe")
    {
        handle.makeFile = nullptr;
        handle.mouseDrag (dragEvent (handle, 20.0f));
        SUCCEED();
    }
}

TEST_CASE ("PluginEditor builds with its drag handle", "[ui]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    PluginProcessor processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());

    REQUIRE (editor != nullptr);
    CHECK (dynamic_cast<juce::DragAndDropContainer*> (editor.get()) != nullptr);
}
