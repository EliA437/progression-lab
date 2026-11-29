#pragma once

#include "../data/ProgressionLibrary.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <map>
#include <memory>

namespace pl
{

    // The v1 screen: genre tabs on top, a search bar and key selector, then a long scrolling
    // list of progressions you can drag into a DAW. Genres load on a background thread.
    class LibraryView : public juce::Component, private juce::ListBoxModel
    {
    public:
        explicit LibraryView (ProgressionLibrary& library);
        ~LibraryView() override;

        void paint (juce::Graphics&) override;
        void resized() override;

        // Also used by tests.
        void setSearchText (const juce::String& text);
        void setKeyTonic (int tonic); // 0 = C ... 11 = B
        int getNumGenres() const { return static_cast<int> (genres_.size()); }
        int getNumVisibleRows() const { return static_cast<int> (filtered_.size()); }
        bool isLoading() const { return loading_; }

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

        void selectGenre (int index);
        void onLoaded (const std::string& slug, Entries entries);
        void apply (Entries entries);
        void refilter();
        void updateStatus();

        // juce::ListBoxModel
        int getNumRows() override { return getNumVisibleRows(); }
        void paintListBoxItem (int, juce::Graphics&, int, int, bool) override {}
        juce::Component* refreshComponentForRow (int row, bool, juce::Component* existing) override;

        ProgressionLibrary& library_;
        std::vector<GenreInfo> genres_;
        std::map<std::string, Entries> cache_; // genres already loaded
        Entries entries_; // the genre on screen
        std::vector<int> filtered_; // indices into *entries_ that match the search
        std::string currentSlug_;
        int tonic_ = 0;
        bool loading_ = false;
        bool loadFailed_ = false;

        GenreTabs tabs_;
        juce::TextEditor search_;
        juce::Label keyLabel_ { {}, "Key" };
        juce::ComboBox keyBox_;
        juce::ListBox list_ { "progressions", this };
        juce::Label status_, credit_;

        // Declared last so it is destroyed first: it waits for any running load job.
        juce::ThreadPool pool_ { juce::ThreadPoolOptions {}.withNumberOfThreads (1) };
    };

} // namespace pl
