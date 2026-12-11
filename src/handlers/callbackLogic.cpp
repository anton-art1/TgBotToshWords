#include "callbackLogic.h"

CallbackResult processCallback(
    std::optional<UserState>& userState,
    std::optional<Level>& userLevel,
    std::string_view data
)
{
    if (!userState)
    {
        return { CallbackAction::StartRequired, {} };
    }

    if (data == "level_test")
    {
        userState = UserState::TakingLevelTest;
        return { CallbackAction::LevelTestUnavailable, {} };
    }

    if (data == "level_manual")
    {
        userState = UserState::ChoosingLevel;
        return { CallbackAction::ShowLevelOptions, {} };
    }

    if (data.starts_with("level_"))
    {
        if (*userState != UserState::ChoosingLevel)
        {
            return { CallbackAction::ChooseLevelMethodFirst, {} };
        }

        const auto parsedLevel{ parseLevel(std::string{ data }) };
        if (!parsedLevel)
        {
            return { CallbackAction::InvalidLevel, parsedLevel.error() };
        }

        userLevel = parsedLevel.value();
        userState = UserState::MainMenu;
        return { CallbackAction::LevelSelected, {} };
    }

    if (
        data == "study" ||
        data == "study_new" ||
        data == "study_old" ||
        data == "add_word" ||
        data == "statistics" ||
        data == "settings"
    )
    {
        if (*userState != UserState::MainMenu)
        {
            return { CallbackAction::ChooseLevelFirst, {} };
        }

        if (data == "study")
        {
            return { CallbackAction::Study, {} };
        }
        if (data == "study_new")
        {
            return { CallbackAction::StudyNew, {} };
        }
        if (data == "study_old")
        {
            return { CallbackAction::StudyOld, {} };
        }
        if (data == "add_word")
        {
            return { CallbackAction::AddWord, {} };
        }
        if (data == "statistics")
        {
            return { CallbackAction::Statistics, {} };
        }
        return { CallbackAction::Settings, {} };
    }

    return { CallbackAction::Unknown, std::string{ data } };
}
