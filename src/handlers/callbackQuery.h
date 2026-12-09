
#pragma once

#include <cstdint>
#include <unordered_map>

#include "../misc/level.h"
#include "userState.h"

namespace TgBot
{
    class Bot;
}


void registerCallbackQueryHandler(
    TgBot::Bot& bot,
    std::unordered_map<int64_t, UserState>& userStates,
    std::unordered_map<int64_t, Level>& userLevels
);
