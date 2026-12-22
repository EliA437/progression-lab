#include "LibraryView.h"
#include "../engine/ChordName.h"
#include "../engine/RomanNumeral.h"
#include "../engine/SearchMatch.h"

namespace pl
{

    namespace
    {
        const juce::Colour background { 0xff14161b };
        const juce::Colour muted { 0xff7d8696 };
    }

    LibraryView::LibraryView (ProgressionLibrary& library, UserLibrary* user) : library_ (library), user_ (user)
    {
        addAndMakeVisible (preview_);
        genres_ = library_.genres();

        for (const auto& g : genres_)
            tabs_.addTab (g.name, juce::Colour (0xff232832), -1);
        if (user_ != nullptr)
            tabs_.addTab ("User", juce::Colour (0xff2a2f3a), -1);
        tabs_.setMinimumTabScaleFactor (0.6f);
        tabs_.setCurrentTabIndex (0, false);
        tabs_.onChange = [this] (int i) { selectGenre (i); };
        addAndMakeVisible (tabs_);

        search_.setTextToShowWhenEmpty ("Search  (I V vi IV   |   Am   |   Fmaj7)", muted);
        search_.setFont (juce::FontOptions (16.0f));
        search_.onTextChange = [this] { refilter(); };
        addAndMakeVisible (search_);

        keyLabel_.setColour (juce::Label::textColourId, muted);
        keyLabel_.setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (keyLabel_);
        for (int t = 0; t < 12; ++t)
            keyBox_.addItem (noteName (t), t + 1);
        keyBox_.setSelectedId (1, juce::dontSendNotification);
        keyBox_.onChange = [this] { setKeyTonic (keyBox_.getSelectedId() - 1); };
        addAndMakeVisible (keyBox_);

        generateButton_.onClick = [this] { generateProgression(); };
        addAndMakeVisible (generateButton_);
        modeBox_.addItem ("Major", 1);
        modeBox_.addItem ("Minor", 2);
        modeBox_.setSelectedId (1, juce::dontSendNotification);
        addAndMakeVisible (modeBox_);
        lengthBox_.addItem ("4 chords", 4);
        lengthBox_.addItem ("8 chords", 8);
        lengthBox_.setSelectedId (4, juce::dontSendNotification);
        addAndMakeVisible (lengthBox_);
        weirdnessLabel_.setColour (juce::Label::textColourId, muted);
        weirdnessLabel_.setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (weirdnessLabel_);
        weirdness_.setRange (0.5, 1.5);
        weirdness_.setValue (1.0, juce::dontSendNotification);
        addAndMakeVisible (weirdness_);
        addChildComponent (generatedRow_);

        list_.setRowHeight (58);
        list_.setColour (juce::ListBox::backgroundColourId, juce::Colour (0xff181b21));
        addAndMakeVisible (list_);

        status_.setColour (juce::Label::textColourId, muted);
        status_.setFont (juce::FontOptions (12.0f));
        addAndMakeVisible (status_);

        credit_.setText ("Chord data: Chordonomicon (CC BY-NC 4.0)", juce::dontSendNotification);
        credit_.setColour (juce::Label::textColourId, muted.withAlpha (0.7f));
        credit_.setFont (juce::FontOptions (11.0f));
        credit_.setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (credit_);

        if (!genres_.empty())
            selectGenre (0);
        else
            updateStatus();
    }

    LibraryView::~LibraryView()
    {
        list_.setModel (nullptr);
    }

    void LibraryView::paint (juce::Graphics& g)
    {
        g.fillAll (background);
    }

    void LibraryView::resized()
    {
        auto area = getLocalBounds();
        preview_.setBounds (area.removeFromTop (juce::jlimit (150, 280, static_cast<int> (static_cast<float> (getHeight()) * 0.38f))));
        tabs_.setBounds (area.removeFromTop (38));

        auto controls = area.removeFromTop (50).reduced (12, 9);
        keyBox_.setBounds (controls.removeFromRight (72));
        keyLabel_.setBounds (controls.removeFromRight (44));
        controls.removeFromRight (6);
        search_.setBounds (controls);

        auto generator = area.removeFromTop (40).reduced (12, 5);
        generateButton_.setBounds (generator.removeFromLeft (100));
        generator.removeFromLeft (8);
        modeBox_.setBounds (generator.removeFromLeft (90));
        generator.removeFromLeft (8);
        lengthBox_.setBounds (generator.removeFromLeft (100));
        weirdnessLabel_.setBounds (generator.removeFromLeft (90));
        weirdness_.setBounds (generator.removeFromLeft (juce::jmin (200, generator.getWidth())));
        if (generated_)
            generatedRow_.setBounds (area.removeFromTop (58));

        auto bottom = area.removeFromBottom (24).reduced (12, 0);
        credit_.setBounds (bottom.removeFromRight (bottom.getWidth() / 2));
        status_.setBounds (bottom);
        list_.setBounds (area);
    }

    void LibraryView::setSearchText (const juce::String& text)
    {
        search_.setText (text, juce::dontSendNotification); // TextEditor's own callback is async
        refilter();
    }

    void LibraryView::setKeyTonic (int tonic)
    {
        tonic_ = ((tonic % 12) + 12) % 12;
        keyBox_.setSelectedId (tonic_ + 1, juce::dontSendNotification);
        if (hasSelection_)
            preview_.setProgression (selected_.chords, Key { tonic_, selected_.minor });
        refilter(); // chord names are searchable, so a new key can change the matches
        refreshGenerated();
    }

    void LibraryView::selectGenre (int index)
    {
        generated_.reset(); // it belongs to the tab it was made on
        refreshGenerated();
        if (user_ != nullptr && index == getNumGenres())
        {
            currentSlug_ = userSlug;
            loadFailed_ = false;
            loadUserTab();
            return;
        }
        if (index < 0 || index >= getNumGenres())
            return;

        currentSlug_ = genres_[static_cast<std::size_t> (index)].slug;
        loadFailed_ = false;

        if (auto it = cache_.find (currentSlug_); it != cache_.end())
        {
            apply (it->second.entries);
            return;
        }

        loading_ = true;
        entries_.reset();
        refilter();

        // DB work stays off the message thread. One worker, so queries never overlap.
        pool_.addJob ([this, slug = currentSlug_, safe = juce::Component::SafePointer<LibraryView> (this)] {
            Genre result;
            try
            {
                result.entries = std::make_shared<const std::vector<LibraryEntry>> (library_.loadGenre (slug));
                auto model = std::make_shared<MarkovModel>();
                for (const auto& e : *result.entries)
                    model->add (e.minor, e.chords);
                result.model = std::move (model);
            } catch (const std::exception&)
            {
            }
            juce::MessageManager::callAsync ([safe, slug, result] {
                if (safe != nullptr)
                    safe->onLoaded (slug, result);
            });
        });
    }

    void LibraryView::loadUserTab()
    {
        // user.db is tiny and local, so this is fine on the message thread.
        Entries entries;
        try
        {
            entries = std::make_shared<const std::vector<LibraryEntry>> (user_->starred());
        } catch (const std::exception&)
        {
            loadFailed_ = true;
        }
        apply (entries);
    }

    void LibraryView::selectEntry (const LibraryEntry& entry)
    {
        selected_ = entry;
        hasSelection_ = true;
        selectedId_ = entry.id;
        selectedSlug_ = currentSlug_;
        preview_.setProgression (entry.chords, Key { tonic_, entry.minor });
        list_.updateContent();
        list_.repaint();
        refreshGenerated();
    }

    void LibraryView::toggleStar (const LibraryEntry& entry, bool starred)
    {
        if (user_ == nullptr)
            return;
        try
        {
            user_->setStarred (entry, starred);
        } catch (const std::exception&)
        {
            return;
        }

        // The click came from inside a row component. On the User tab the row disappears,
        // so rebuild the list after the click has finished.
        juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<LibraryView> (this)] {
            if (safe == nullptr)
                return;
            safe->refreshGenerated();
            if (safe->isUserTab())
                safe->loadUserTab();
            else
                safe->list_.updateContent(), safe->list_.repaint();
        });
    }

    void LibraryView::selectVisibleRow (int row)
    {
        if (entries_ != nullptr && row >= 0 && row < getNumVisibleRows())
            selectEntry ((*entries_)[static_cast<std::size_t> (filtered_[static_cast<std::size_t> (row)])]);
    }

    void LibraryView::toggleStarOnVisibleRow (int row)
    {
        if (user_ == nullptr || entries_ == nullptr || row < 0 || row >= getNumVisibleRows())
            return;
        const auto& e = (*entries_)[static_cast<std::size_t> (filtered_[static_cast<std::size_t> (row)])];
        toggleStar (e, !user_->isStarred (e));
    }

    void LibraryView::generateProgression()
    {
        const auto it = cache_.find (currentSlug_);
        if (loading_ || it == cache_.end())
            return;

        const GenParams params { modeBox_.getSelectedId() == 2, lengthBox_.getSelectedId(), weirdness_.getValue() };
        auto chords = generate ({ { it->second.model.get(), 1.0 } }, params, rng_);
        if (!chords)
        {
            status_.setText ("Not enough data to generate that. Try the other mode.", juce::dontSendNotification);
            return;
        }

        LibraryEntry entry;
        entry.id = nextGeneratedId_--;
        entry.minor = params.minor;
        entry.label = progressionLabel (*chords);
        entry.chords = std::move (*chords);
        generated_ = entry;
        updateStatus();
        selectEntry (entry);
    }

    void LibraryView::refreshGenerated()
    {
        generateButton_.setEnabled (!loading_ && cache_.count (currentSlug_) > 0);
        if (generated_)
            setUpRow (generatedRow_, *generated_, false);
        if (generatedRow_.isVisible() != generated_.has_value())
        {
            generatedRow_.setVisible (generated_.has_value());
            resized();
        }
    }

    void LibraryView::setUpRow (ProgressionRow& row, const LibraryEntry& entry, bool stripe)
    {
        row.onSelect = [this] (const LibraryEntry& e) { selectEntry (e); };
        row.onToggleStar = [this] (const LibraryEntry& e, bool on) { toggleStar (e, on); };
        const bool starred = user_ != nullptr && (isUserTab() || user_->isStarred (entry));
        row.setEntry (entry, tonic_, stripe, starred, hasSelection_ && selectedSlug_ == currentSlug_ && selectedId_ == entry.id);
    }

    void LibraryView::onLoaded (const std::string& slug, Genre genre)
    {
        const auto entries = genre.entries;
        if (entries != nullptr)
            cache_[slug] = std::move (genre);
        if (slug != currentSlug_)
            return; // the user already switched tabs

        loading_ = false;
        loadFailed_ = entries == nullptr;
        apply (entries);
    }

    void LibraryView::apply (Entries entries)
    {
        loading_ = false;
        entries_ = std::move (entries);
        refilter();
        refreshGenerated();
        list_.scrollToEnsureRowIsOnscreen (0);
    }

    void LibraryView::refilter()
    {
        filtered_.clear();
        if (entries_ != nullptr)
        {
            const auto query = search_.getText().toStdString();
            const bool all = lowerTokens (query).empty();
            for (std::size_t i = 0; i < entries_->size(); ++i)
            {
                const auto& e = (*entries_)[i];
                if (all || matchesQuery (e.label, query) || matchesQuery (chordNames (e.chords, tonic_), query))
                    filtered_.push_back (static_cast<int> (i));
            }
        }
        list_.updateContent();
        list_.repaint();
        updateStatus();
    }

    void LibraryView::updateStatus()
    {
        juce::String text;
        if (loadFailed_)
            text = "Could not load this genre";
        else if (loading_)
            text = "Loading...";
        else if (isUserTab() && entries_ != nullptr && entries_->empty())
            text = "No starred progressions yet. Click the star next to any progression to keep it here.";
        else if (entries_ != nullptr)
        {
            const int total = static_cast<int> (entries_->size());
            const int shown = getNumVisibleRows();
            text = shown == total ? juce::String (total) + " progressions"
                                  : juce::String (shown) + " of " + juce::String (total) + " progressions";
        }
        status_.setText (text, juce::dontSendNotification);
    }

    juce::Component* LibraryView::refreshComponentForRow (int row, bool, juce::Component* existing)
    {
        if (entries_ == nullptr || row < 0 || row >= getNumVisibleRows())
        {
            delete existing; // ListBox hands us ownership of components it no longer needs
            return nullptr;
        }

        auto* rowComponent = dynamic_cast<ProgressionRow*> (existing);
        if (rowComponent == nullptr)
        {
            delete existing;
            rowComponent = new ProgressionRow();
        }
        const auto& entry = (*entries_)[static_cast<std::size_t> (filtered_[static_cast<std::size_t> (row)])];
        setUpRow (*rowComponent, entry, row % 2 == 1);
        return rowComponent;
    }

} // namespace pl
