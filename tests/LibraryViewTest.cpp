#include "ui/LibraryView.h"
#include "BinaryData.h"

#include <catch2/catch_test_macros.hpp>

namespace
{
    // The view loads genres on a worker thread and reports back on the message thread.
    bool waitUntilLoaded (const pl::LibraryView& view)
    {
        for (int i = 0; i < 200 && view.isLoading(); ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (25);
        return !view.isLoading();
    }
}

TEST_CASE ("LibraryView shows a tab per genre and loads the first one", "[ui]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    auto library = pl::ProgressionLibrary::fromMemory (BinaryData::base_db, static_cast<std::size_t> (BinaryData::base_dbSize));
    const auto genres = library.genres();

    pl::LibraryView view (library);
    view.setSize (700, 600);

    CHECK (view.getNumGenres() == static_cast<int> (genres.size()));
    REQUIRE (waitUntilLoaded (view));
    CHECK (view.getNumVisibleRows() == genres.front().count);
}

TEST_CASE ("LibraryView search filters the list and clearing restores it", "[ui]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    auto library = pl::ProgressionLibrary::fromMemory (BinaryData::base_db, static_cast<std::size_t> (BinaryData::base_dbSize));
    pl::LibraryView view (library);
    view.setSize (700, 600);
    REQUIRE (waitUntilLoaded (view));

    const int all = view.getNumVisibleRows();
    REQUIRE (all > 0);

    view.setSearchText ("I V vi IV");
    const int numeralMatches = view.getNumVisibleRows();
    CHECK (numeralMatches > 0);
    CHECK (numeralMatches < all);

    view.setSearchText ("zzzz");
    CHECK (view.getNumVisibleRows() == 0);

    view.setSearchText ("");
    CHECK (view.getNumVisibleRows() == all);
}

TEST_CASE ("LibraryView chord-name search follows the selected key", "[ui]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    auto library = pl::ProgressionLibrary::fromMemory (BinaryData::base_db, static_cast<std::size_t> (BinaryData::base_dbSize));
    pl::LibraryView view (library);
    view.setSize (700, 600);
    REQUIRE (waitUntilLoaded (view));

    // "C G Am F" in C is the same progression as "D A Bm G" in D.
    view.setSearchText ("C G Am F");
    const int inC = view.getNumVisibleRows();
    REQUIRE (inC > 0);

    view.setKeyTonic (2);
    view.setSearchText ("D A Bm G");
    CHECK (view.getNumVisibleRows() == inC);
}

TEST_CASE ("LibraryView stars go to the User tab and persist", "[ui]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    auto library = pl::ProgressionLibrary::fromMemory (BinaryData::base_db, static_cast<std::size_t> (BinaryData::base_dbSize));
    pl::UserLibrary user (":memory:");
    pl::LibraryView view (library, &user);
    view.setSize (700, 800);
    REQUIRE (waitUntilLoaded (view));
    CHECK (view.getNumGenres() > 0);

    view.toggleStarOnVisibleRow (0);
    view.toggleStarOnVisibleRow (1);
    CHECK (user.starred().size() == 2);

    view.selectTab (view.getNumGenres()); // the User tab comes after the genres
    CHECK (view.isUserTab());
    CHECK (view.getNumVisibleRows() == 2);

    // Unstarring on the User tab removes the row (after the async refresh).
    view.toggleStarOnVisibleRow (0);
    juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
    CHECK (view.getNumVisibleRows() == 1);
    CHECK (user.starred().size() == 1);
}

TEST_CASE ("LibraryView preview shows the selected row", "[ui]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    auto library = pl::ProgressionLibrary::fromMemory (BinaryData::base_db, static_cast<std::size_t> (BinaryData::base_dbSize));
    pl::LibraryView view (library);
    view.setSize (700, 800);
    REQUIRE (waitUntilLoaded (view));

    CHECK (view.getPreview().getTotalBeats() == 16.0); // empty state
    view.selectVisibleRow (0);
    CHECK (view.getPreview().getTotalBeats() > 0.0);
}

TEST_CASE ("LibraryView Generate tab makes, saves and removes progressions", "[ui]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    auto library = pl::ProgressionLibrary::fromMemory (BinaryData::base_db, static_cast<std::size_t> (BinaryData::base_dbSize));
    pl::UserLibrary user (":memory:");
    pl::LibraryView view (library, &user);
    view.setSize (700, 800);
    REQUIRE (waitUntilLoaded (view));

    view.setSearchText ("zzzz"); // a leftover search must not hide the saved list
    view.selectGenerateTab();
    REQUIRE (view.isGenerateTab());
    REQUIRE (waitUntilLoaded (view));
    CHECK (view.getNumVisibleRows() == 0);

    view.generateProgression();
    REQUIRE (view.getGenerated().has_value());
    CHECK (view.getGenerated()->chords.size() == 4);
    CHECK (view.getPreview().getTotalBeats() == 16.0);
    CHECK (user.savedGenerated().empty()); // nothing is saved until asked

    view.saveGenerated();
    view.saveGenerated();
    CHECK (view.getNumVisibleRows() == 1);
    CHECK (user.starred().empty());

    view.selectTab (0);
    view.selectGenerateTab();
    CHECK (view.getNumVisibleRows() == 1);

    view.removeSavedOnVisibleRow (0);
    juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
    CHECK (view.getNumVisibleRows() == 0);
    CHECK (user.savedGenerated().empty());
}
