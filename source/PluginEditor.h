#pragma once

#include "BinaryData.h"
#include "PluginProcessor.h"
#include "data/ProgressionLibrary.h"
#include "data/UserLibrary.h"
#include "melatonin_inspector/melatonin_inspector.h"
#include "ui/LibraryView.h"

//==============================================================================
// DragAndDropContainer: required for dragging MIDI files out of the window into the DAW.
class PluginEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    PluginProcessor& processorRef;

    // The library reads the database embedded in the plugin (BinaryData::base_db).
    std::unique_ptr<pl::ProgressionLibrary> library;
    // user.db lives in the per-user app-data folder and holds starred progressions.
    std::unique_ptr<pl::UserLibrary> userLibrary;
    std::unique_ptr<pl::LibraryView> view;
    juce::Label errorLabel;

#if JUCE_DEBUG
    std::unique_ptr<melatonin::Inspector> inspector;
    juce::TextButton inspectButton { "Inspect the UI" };
#endif

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
