#include "PluginEditor.h"

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    juce::ignoreUnused (processorRef);

    try
    {
        library = std::make_unique<pl::ProgressionLibrary> (
            pl::ProgressionLibrary::fromMemory (BinaryData::base_db, static_cast<std::size_t> (BinaryData::base_dbSize)));
        try
        {
            const auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Progression Lab");
            dir.createDirectory();
            userLibrary = std::make_unique<pl::UserLibrary> (dir.getChildFile ("user.db").getFullPathName().toStdString());
        } catch (const std::exception&)
        {
            userLibrary.reset(); // no stars this session, but the library still works
        }
        view = std::make_unique<pl::LibraryView> (*library, userLibrary.get());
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
    setResizeLimits (560, 560, 1400, 1200);
    setSize (760, 820);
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
