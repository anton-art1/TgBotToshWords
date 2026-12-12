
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
    LevelTestUnavailable,
    ShowLevelOptions,
    LevelSelected,
    InvalidLevel,
    ChooseLevelMethodFirst,
    ChooseLevelFirst,
    Study,
    AddWord,
    Statistics,
    Settings,
    StudyNew,
    StudyOld,
    StudyOldSurrender,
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
