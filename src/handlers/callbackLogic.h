#pragma once

#include <optional>
#include <string>
#include <string_view>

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
