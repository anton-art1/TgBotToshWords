#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "../misc/level.h"
#include "userState.h"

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
