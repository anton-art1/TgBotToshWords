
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

    bool matchesOneOfForms(
        std::string_view answer,
        std::string_view forms
    )
    {
        while (true)
        {
            const auto separator{ forms.find('/') };
            const auto form{ forms.substr(0, separator) };
            if (normalizeAnswer(answer) == normalizeAnswer(form))
            {
                return true;
            }
            if (separator == std::string_view::npos)
            {
                return false;
            }
            forms.remove_prefix(separator + 1);
        }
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
        return { CallbackAction::LevelTestStarted, {} };
    }

    if (data == "level_test_cancel")
    {
        if (*userState != UserState::TakingLevelTest)
        {
            return { CallbackAction::ChooseLevelMethodFirst, {} };
        }

        userState = UserState::ChoosingLevelMethod;
        return { CallbackAction::LevelTestCancelled, {} };
    }

    if (data.starts_with("level_test_answer:"))
    {
        if (*userState != UserState::TakingLevelTest)
        {
            return { CallbackAction::ChooseLevelMethodFirst, {} };
        }

        return { CallbackAction::LevelTestAnswer, std::string{ data } };
    }

    if (data == "level_manual")
    {
        userState = UserState::ChoosingLevel;
        return { CallbackAction::ShowLevelOptions, {} };
    }

    if (data == "settings_change_level")
    {
        if (*userState != UserState::MainMenu)
        {
            return { CallbackAction::ChooseLevelFirst, {} };
        }

        userState = UserState::ChoosingLevel;
        return { CallbackAction::SettingsChangeLevel, {} };
    }

    if (data == "settings_cancel_level")
    {
        if (*userState != UserState::ChoosingLevel)
        {
            return { CallbackAction::ChooseLevelMethodFirst, {} };
        }

        userState = UserState::MainMenu;
        return { CallbackAction::SettingsCancelLevel, {} };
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
        data == "main_menu" ||
        data == "study_new" ||
        data == "study_old" ||
        data == "study_old_surrender" ||
        data == "study_irregular_verbs" ||
        data == "irregular_next" ||
        data == "irregular_cancel" ||
        data == "add_word" ||
        data == "statistics" ||
        data == "settings" ||
        data == "settings_support" ||
        data == "settings_my_tickets" ||
        data == "settings_all_tickets"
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
        if (data == "main_menu")
        {
            return { CallbackAction::MainMenu, {} };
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
        if (data == "study_irregular_verbs")
        {
            return { CallbackAction::StudyIrregularVerbs, {} };
        }
        if (data == "irregular_next")
        {
            return { CallbackAction::IrregularVerbNext, {} };
        }
        if (data == "irregular_cancel")
        {
            return { CallbackAction::IrregularVerbCancel, {} };
        }
        if (data == "add_word")
        {
            return { CallbackAction::AddWord, {} };
        }
        if (data == "statistics")
        {
            return { CallbackAction::Statistics, {} };
        }
        if (data == "settings_support")
        {
            return { CallbackAction::SettingsSupport, {} };
        }
        if (data == "settings_my_tickets")
        {
            return { CallbackAction::SettingsMyTickets, {} };
        }
        if (data == "settings_all_tickets")
        {
            return { CallbackAction::SettingsAllTickets, {} };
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


bool matchesIrregularVerbAnswer(
    std::string_view answer,
    std::string_view pastSimpleForms,
    std::string_view pastParticipleForms
)
{
    const auto trimWhitespace = [](std::string_view value)
    {
        const auto first{ value.find_first_not_of(" \t\n\r") };
        if (first == std::string_view::npos)
        {
            return std::string_view{};
        }
        const auto last{ value.find_last_not_of(" \t\n\r") };
        return value.substr(first, last - first + 1);
    };

    const auto comma{ answer.find(',') };
    std::string_view pastSimple;
    std::string_view pastParticiple;
    if (comma != std::string_view::npos)
    {
        if (answer.find(',', comma + 1) != std::string_view::npos)
        {
            return false;
        }
        pastSimple = trimWhitespace(answer.substr(0, comma));
        pastParticiple = trimWhitespace(answer.substr(comma + 1));
    }
    else
    {
        answer = trimWhitespace(answer);
        const auto separator{ answer.find_first_of(" \t\n\r") };
        if (separator == std::string_view::npos)
        {
            return false;
        }
        pastSimple = answer.substr(0, separator);
        pastParticiple = trimWhitespace(answer.substr(separator + 1));
    }
    if (
        pastSimple.empty() ||
        pastParticiple.empty() ||
        pastSimple.find_first_of(" \t\n\r") != std::string_view::npos ||
        pastParticiple.find_first_of(" \t\n\r") != std::string_view::npos
    )
    {
        return false;
    }

    return matchesOneOfForms(pastSimple, pastSimpleForms) &&
        matchesOneOfForms(pastParticiple, pastParticipleForms);
}
