
#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "../misc/level.h"
#include "../misc/userState.h"

enum class CallbackAction
{
    StartRequired,
    LevelTestStarted,
    LevelTestAnswer,
    LevelTestCancelled,
    ShowLevelOptions,
    LevelSelected,
    InvalidLevel,
    ChooseLevelMethodFirst,
    ChooseLevelFirst,
    Study,
    MainMenu,
    SettingsChangeLevel,
    SettingsCancelLevel,
    SettingsSupport,
    SettingsMyTickets,
    SettingsAllTickets,
    AddWord,
    Statistics,
    Settings,
    StudyNew,
    StudyOld,
    StudyOldSurrender,
    StudyIrregularVerbs,
    IrregularVerbNext,
    IrregularVerbCancel,
    Unknown
};

struct CallbackResult
{
    CallbackAction action;
    std::string detail;
};

CallbackResult processCallback(
    std::optional<UserState>& userState,
    std::optional<Level>& userLevel,
    std::string_view data
);

bool matchesTranslation(
    std::string_view answer,
    const std::vector<std::string>& translations
);

bool matchesIrregularVerbAnswer(
    std::string_view answer,
    std::string_view pastSimpleForms,
    std::string_view pastParticipleForms
);
