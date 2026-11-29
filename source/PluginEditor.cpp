#include "PluginEditor.h"

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    juce::ignoreUnused (processorRef);

    try
    {
        library = std::make_unique<pl::ProgressionLibrary> (
            pl::ProgressionLibrary::fromMemory (BinaryData::base_db, static_cast<std::size_t> (BinaryData::base_dbSize)));
        view = std::make_unique<pl::LibraryView> (*library);
        addAndMakeVisible (*view);
    } catch (const std::exception&)
    {
        errorLabel.setText ("Could not open the chord library.", juce::dontSendNotification);
        errorLabel.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (errorLabel);
    }

#if JUCE_DEBUG
    // Developer tool: melatonin inspector. Not in release builds.
    addAndMakeVisible (inspectButton);
    inspectButton.onClick = [this] {
        if (!inspector)
        {
            inspector = std::make_unique<melatonin::Inspector> (*this);
            inspector->onClose = [this]() { inspector.reset(); };
        }
        inspector->setVisible (true);
    };
#endif

    setResizable (true, true);
    setResizeLimits (560, 420, 1400, 1200);
    setSize (760, 640);
}

PluginEditor::~PluginEditor() = default;

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff14161b));
}

void PluginEditor::resized()
{
    auto area = getLocalBounds();
#if JUCE_DEBUG
    inspectButton.setBounds (area.removeFromBottom (24).removeFromRight (120));
#endif
    if (view != nullptr)
        view->setBounds (area);
    errorLabel.setBounds (area);
}
