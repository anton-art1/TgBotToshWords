#include "callbackLogic.h"

#include <algorithm>
#include <cctype>

namespace
{
    std::string normalizeAnswer(std::string_view answer)
    {
        const auto first{ answer.find_first_not_of(" \t\n\r") };
        if (first == std::string_view::npos)
        {
            return {};
        }

        const auto last{ answer.find_last_not_of(" \t\n\r") };
        std::string normalized{ answer.substr(first, last - first + 1) };
        for (std::size_t index{}; index < normalized.size(); ++index)
        {
            const auto character{
                static_cast<unsigned char>(normalized[index])
            };
            if (character < 0x80)
            {
                normalized[index] = static_cast<char>(std::tolower(character));
                continue;
            }

            if (
                character == 0xD0 &&
                index + 1 < normalized.size()
            )
            {
                const auto next{
                    static_cast<unsigned char>(normalized[index + 1])
                };
                if (next == 0x81)
                {
                    normalized[index] = static_cast<char>(0xD1);
                    normalized[index + 1] = static_cast<char>(0x91);
                }
                else if (next >= 0x80 && next <= 0x8F)
                {
                    normalized[index] = static_cast<char>(0xD1);
                    normalized[index + 1] =
                        static_cast<char>(next + 0x10);
                }
                else if (next >= 0x90 && next <= 0x9F)
                {
                    normalized[index + 1] =
                        static_cast<char>(next + 0x20);
                }
                else if (next >= 0xA0 && next <= 0xAF)
                {
                    normalized[index] = static_cast<char>(0xD1);
                    normalized[index + 1] =
                        static_cast<char>(next - 0x20);
                }
                ++index;
            }
        }

        return normalized;
    }
}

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
        data == "study_old_surrender" ||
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
        if (data == "study_old_surrender")
        {
            return { CallbackAction::StudyOldSurrender, {} };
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


bool matchesTranslation(
    std::string_view answer,
    const std::vector<std::string>& translations
)
{
    const std::string normalizedAnswer{ normalizeAnswer(answer) };
    if (normalizedAnswer.empty())
    {
        return false;
    }

    return std::any_of(
        translations.begin(),
        translations.end(),
        [&normalizedAnswer](const std::string& translation)
        {
            return normalizeAnswer(translation) == normalizedAnswer;
        }
    );
}
