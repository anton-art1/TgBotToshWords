
#pragma once

#include <cstdint>
#include <unordered_map>

#include "userState.h"

namespace TgBot
{
    class Bot;
}


void registerStartHandler(
    TgBot::Bot& bot,
    std::unordered_map<int64_t, UserState>& userStates
);
