#pragma once

#include "../data/ProgressionLibrary.h"
#include "../data/UserLibrary.h"
#include "../engine/Markov.h"
#include "PianoRollPreview.h"
#include "ProgressionRow.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <map>
#include <memory>
#include <set>

namespace pl
{

    // The v1 screen: a piano-roll preview on top, then genre tabs (plus a User tab of starred progressions and a Generate tab), a search bar and key selector, then a long scrolling
    // list of progressions you can drag into a DAW. Genres load on a background thread.
    class LibraryView : public juce::Component, private juce::ListBoxModel
    {
    public:
        // `user` may be null (no stars, no User tab). Both must outlive the view.
        explicit LibraryView (ProgressionLibrary& library, UserLibrary* user = nullptr);
        ~LibraryView() override;

        void paint (juce::Graphics&) override;
        void resized() override;

        // Also used by tests.
        void setSearchText (const juce::String& text);
        void setKeyTonic (int tonic); // 0 = C ... 11 = B
        int getNumGenres() const { return static_cast<int> (genres_.size()); }
        int getNumVisibleRows() const { return static_cast<int> (filtered_.size()); }
        bool isLoading() const { return loading_ || !pending_.empty(); }
        void selectTab (int index) { tabs_.setCurrentTabIndex (index); }
        bool isUserTab() const { return currentSlug_ == userSlug; }
        // Preview + star hooks, also used by tests (the real UI reaches them through row clicks).
        void selectVisibleRow (int row);
        void toggleStarOnVisibleRow (int row);
        const PianoRollPreview& getPreview() const { return preview_; }
        void selectGenerateTab() { selectTab (generateTabIndex()); }
        bool isGenerateTab() const { return currentSlug_ == generateSlug; }
        void generateProgression(); // a new one in the chosen style (Generate tab only)
        void saveGenerated(); // keeps the latest one in the saved list
        void removeSavedOnVisibleRow (int row);
        const std::optional<LibraryEntry>& getGenerated() const { return generated_; }

    private:
        using Entries = std::shared_ptr<const std::vector<LibraryEntry>>;

        // TabbedButtonBar tells subclasses (not listeners) when the tab changes.
        struct GenreTabs : juce::TabbedButtonBar
        {
            GenreTabs() : juce::TabbedButtonBar (juce::TabbedButtonBar::TabsAtTop) {}
            std::function<void (int)> onChange;
            void currentTabChanged (int index, const juce::String&) override
            {
                if (onChange)
                    onChange (index);
            }
        };

        struct Genre // what a load job produces
        {
            Entries entries;
            std::shared_ptr<const MarkovModel> model;
        };

        static inline const std::string userSlug = "__user";
        static inline const std::string generateSlug = "__generate";

        void selectGenre (int index);
        void loadUserTab();
        void selectEntry (const LibraryEntry& entry);
        void toggleStar (const LibraryEntry& entry, bool starred);
        void onLoaded (const std::string& slug, Genre genre);
        void requestGenre (const std::string& slug); // loads on the worker thread, once
        int generateTabIndex() const { return getNumGenres() + (user_ != nullptr ? 1 : 0); }
        std::string styleSlug() const;
        void loadSavedList();
        void removeSaved (const LibraryEntry& entry);
        void updateGeneratorVisibility();
        void setUpRow (ProgressionRow& row, const LibraryEntry& entry, bool stripe);
        void refreshGenerated();
        void apply (Entries entries);
        void refilter();
        void updateStatus();

        // juce::ListBoxModel
        int getNumRows() override { return getNumVisibleRows(); }
        void paintListBoxItem (int, juce::Graphics&, int, int, bool) override {}
        juce::Component* refreshComponentForRow (int row, bool, juce::Component* existing) override;

        ProgressionLibrary& library_;
        UserLibrary* user_;
        std::vector<GenreInfo> genres_;
        std::map<std::string, Genre> cache_; // genres already loaded
        std::set<std::string> pending_; // genres being loaded
        Entries entries_; // the genre on screen
        std::vector<int> filtered_; // indices into *entries_ that match the search
        std::string currentSlug_;
        int tonic_ = 0;
        int selectedId_ = -1; // row id highlighted in the list; -1 = none
        std::string selectedSlug_; // ...in this tab (ids are only unique within one)
        LibraryEntry selected_; // what the preview shows
        bool hasSelection_ = false;
        bool loading_ = false;
        bool loadFailed_ = false;

        PianoRollPreview preview_;
        GenreTabs tabs_;
        juce::TextEditor search_;
        juce::Label keyLabel_ { {}, "Key" };
        juce::ComboBox keyBox_;
        juce::ListBox list_ { "progressions", this };
        juce::Label status_, credit_;

        juce::TextButton generateButton_ { "Generate" };
        juce::ComboBox styleBox_, modeBox_, lengthBox_;
        juce::Label weirdnessLabel_ { {}, "Weirdness" };
        juce::Slider weirdness_ { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
        ProgressionRow generatedRow_;
        std::optional<LibraryEntry> generated_; // the latest result, shown on the Generate tab
        juce::Label placeholder_, savedLabel_ { {}, "Saved" };
        int nextGeneratedId_ = -2; // negative, so it never matches a database id
        std::mt19937 rng_ { std::random_device {}() };

        // Declared last so it is destroyed first: it waits for any running load job.
        juce::ThreadPool pool_ { juce::ThreadPoolOptions {}.withNumberOfThreads (1) };
    };

} // namespace pl
