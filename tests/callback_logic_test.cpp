#define BOOST_TEST_MODULE CallbackLogicTests
#include <boost/test/included/unit_test.hpp>

#include "handlers/callbackLogic.h"

BOOST_AUTO_TEST_CASE(level_test_starts_test_flow)
{
    std::optional<UserState> state{ UserState::ChoosingLevelMethod };
    std::optional<Level> level;

    const auto result{ processCallback(state, level, "level_test") };

    BOOST_CHECK(result.action == CallbackAction::LevelTestStarted);
    BOOST_REQUIRE(state);
    BOOST_CHECK(*state == UserState::TakingLevelTest);
}

BOOST_AUTO_TEST_CASE(level_test_answer_is_recognized_only_during_test)
{
    std::optional<UserState> state{ UserState::TakingLevelTest };
    std::optional<Level> level;

    const auto result{
        processCallback(state, level, "level_test_answer:0:0")
    };
    BOOST_CHECK(result.action == CallbackAction::LevelTestAnswer);

    state = UserState::MainMenu;
    const auto invalid{
        processCallback(state, level, "level_test_answer:0:0")
    };
    BOOST_CHECK(
        invalid.action == CallbackAction::ChooseLevelMethodFirst
    );
}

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
    const auto surrender{ processCallback(state, level, "study_old_surrender") };

    BOOST_CHECK(
        static_cast<int>(newWord.action) ==
        static_cast<int>(CallbackAction::StudyNew)
    );
    BOOST_CHECK(
        static_cast<int>(oldWord.action) ==
        static_cast<int>(CallbackAction::StudyOld)
    );
    BOOST_CHECK(
        static_cast<int>(surrender.action) ==
        static_cast<int>(CallbackAction::StudyOldSurrender)
    );
}

BOOST_AUTO_TEST_CASE(irregular_verb_practice_callbacks_are_recognized)
{
    std::optional<UserState> state{ UserState::MainMenu };
    std::optional<Level> level{ Level::A1 };

    const auto start{
        processCallback(state, level, "study_irregular_verbs")
    };
    const auto next{ processCallback(state, level, "irregular_next") };
    const auto cancel{ processCallback(state, level, "irregular_cancel") };

    BOOST_CHECK(start.action == CallbackAction::StudyIrregularVerbs);
    BOOST_CHECK(next.action == CallbackAction::IrregularVerbNext);
    BOOST_CHECK(cancel.action == CallbackAction::IrregularVerbCancel);
}

BOOST_AUTO_TEST_CASE(main_menu_callback_returns_to_main_menu)
{
    std::optional<UserState> state{ UserState::MainMenu };
    std::optional<Level> level{ Level::A1 };

    const auto result{ processCallback(state, level, "main_menu") };

    BOOST_CHECK(
        static_cast<int>(result.action) ==
        static_cast<int>(CallbackAction::MainMenu)
    );
}

BOOST_AUTO_TEST_CASE(settings_can_start_and_cancel_level_change)
{
    std::optional<UserState> state{ UserState::MainMenu };
    std::optional<Level> level{ Level::A1 };

    const auto start{ processCallback(state, level, "settings_change_level") };
    BOOST_CHECK(start.action == CallbackAction::SettingsChangeLevel);
    BOOST_REQUIRE(state);
    BOOST_CHECK(*state == UserState::ChoosingLevel);

    const auto cancel{ processCallback(state, level, "settings_cancel_level") };
    BOOST_CHECK(cancel.action == CallbackAction::SettingsCancelLevel);
    BOOST_REQUIRE(state);
    BOOST_CHECK(*state == UserState::MainMenu);
    BOOST_REQUIRE(level);
    BOOST_CHECK(*level == Level::A1);
}

BOOST_AUTO_TEST_CASE(settings_level_selection_saves_new_level_and_returns_to_menu)
{
    std::optional<UserState> state{ UserState::MainMenu };
    std::optional<Level> level{ Level::A1 };

    const auto start{ processCallback(state, level, "settings_change_level") };
    BOOST_CHECK(start.action == CallbackAction::SettingsChangeLevel);

    const auto selected{ processCallback(state, level, "level_B2") };
    BOOST_CHECK(selected.action == CallbackAction::LevelSelected);
    BOOST_REQUIRE(state);
    BOOST_CHECK(*state == UserState::MainMenu);
    BOOST_REQUIRE(level);
    BOOST_CHECK(*level == Level::B2);
}

BOOST_AUTO_TEST_CASE(settings_support_callback_is_recognized_from_main_menu)
{
    std::optional<UserState> state{ UserState::MainMenu };
    std::optional<Level> level{ Level::A1 };

    const auto result{ processCallback(state, level, "settings_support") };

    BOOST_CHECK(result.action == CallbackAction::SettingsSupport);
}

BOOST_AUTO_TEST_CASE(settings_ticket_list_callbacks_are_recognized_from_main_menu)
{
    std::optional<UserState> state{ UserState::MainMenu };
    std::optional<Level> level{ Level::A1 };

    const auto myTickets{
        processCallback(state, level, "settings_my_tickets")
    };
    const auto allTickets{
        processCallback(state, level, "settings_all_tickets")
    };

    BOOST_CHECK(myTickets.action == CallbackAction::SettingsMyTickets);
    BOOST_CHECK(allTickets.action == CallbackAction::SettingsAllTickets);
}

BOOST_AUTO_TEST_CASE(translation_matching_ignores_russian_case_and_outer_spaces)
{
    const std::vector<std::string> translations{ "яблоко", "плод яблони" };

    BOOST_CHECK(matchesTranslation("  ЯБЛОКО \n", translations));
    BOOST_CHECK(matchesTranslation("Плод яблони", translations));
    BOOST_CHECK(!matchesTranslation("груша", translations));
}

BOOST_AUTO_TEST_CASE(irregular_verb_answers_match_both_forms_and_variants)
{
    BOOST_CHECK(matchesIrregularVerbAnswer(" WENT, gone ", "went", "gone"));
    BOOST_CHECK(matchesIrregularVerbAnswer("were been", "was/were", "been"));
    BOOST_CHECK(matchesIrregularVerbAnswer("got, gotten", "got", "got/gotten"));
    BOOST_CHECK(!matchesIrregularVerbAnswer("went", "went", "gone"));
    BOOST_CHECK(!matchesIrregularVerbAnswer("went, gone, go", "went", "gone"));
    BOOST_CHECK(!matchesIrregularVerbAnswer("went gone extra", "went", "gone"));
}
