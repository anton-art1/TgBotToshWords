#define BOOST_TEST_MODULE CallbackLogicTests
#include <boost/test/included/unit_test.hpp>

#include "handlers/callbackLogic.h"

BOOST_AUTO_TEST_CASE(manual_level_selection_updates_state)
{
    std::optional<UserState> state{ UserState::ChoosingLevelMethod };
    std::optional<Level> level;

    const auto result{ processCallback(state, level, "level_manual") };

    BOOST_CHECK(
        static_cast<int>(result.action) ==
        static_cast<int>(CallbackAction::ShowLevelOptions)
    );
    BOOST_REQUIRE(state);
    BOOST_CHECK(
        static_cast<int>(*state) ==
        static_cast<int>(UserState::ChoosingLevel)
    );
}

BOOST_AUTO_TEST_CASE(valid_level_selection_stores_level_and_enters_main_menu)
{
    std::optional<UserState> state{ UserState::ChoosingLevel };
    std::optional<Level> level;

    const auto result{ processCallback(state, level, "level_B2") };

    BOOST_CHECK(
        static_cast<int>(result.action) ==
        static_cast<int>(CallbackAction::LevelSelected)
    );
    BOOST_REQUIRE(state);
    BOOST_CHECK(
        static_cast<int>(*state) ==
        static_cast<int>(UserState::MainMenu)
    );
    BOOST_REQUIRE(level);
    BOOST_CHECK(levelToString(*level) == "B2");
}

BOOST_AUTO_TEST_CASE(invalid_level_does_not_change_session)
{
    std::optional<UserState> state{ UserState::ChoosingLevel };
    std::optional<Level> level;

    const auto result{ processCallback(state, level, "level_invalid") };

    BOOST_CHECK(
        static_cast<int>(result.action) ==
        static_cast<int>(CallbackAction::InvalidLevel)
    );
    BOOST_CHECK(!result.detail.empty());
    BOOST_REQUIRE(state);
    BOOST_CHECK(
        static_cast<int>(*state) ==
        static_cast<int>(UserState::ChoosingLevel)
    );
    BOOST_CHECK(!level);
}

BOOST_AUTO_TEST_CASE(menu_action_requires_a_selected_level)
{
    std::optional<UserState> state{ UserState::ChoosingLevelMethod };
    std::optional<Level> level;

    const auto result{ processCallback(state, level, "study") };

    BOOST_CHECK(
        static_cast<int>(result.action) ==
        static_cast<int>(CallbackAction::ChooseLevelFirst)
    );
    BOOST_CHECK(!level);
}

BOOST_AUTO_TEST_CASE(callback_requires_start_command)
{
    std::optional<UserState> state;
    std::optional<Level> level;

    const auto result{ processCallback(state, level, "level_manual") };

    BOOST_CHECK(
        static_cast<int>(result.action) ==
        static_cast<int>(CallbackAction::StartRequired)
    );
    BOOST_CHECK(!state);
}

BOOST_AUTO_TEST_CASE(study_mode_callbacks_are_recognized_from_main_menu)
{
    std::optional<UserState> state{ UserState::MainMenu };
    std::optional<Level> level{ Level::A1 };

    const auto newWord{ processCallback(state, level, "study_new") };
    const auto oldWord{ processCallback(state, level, "study_old") };

    BOOST_CHECK(
        static_cast<int>(newWord.action) ==
        static_cast<int>(CallbackAction::StudyNew)
    );
    BOOST_CHECK(
        static_cast<int>(oldWord.action) ==
        static_cast<int>(CallbackAction::StudyOld)
    );
}
