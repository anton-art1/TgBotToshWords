
#pragma once

#include "../repositories/userRepository.h"

namespace TgBot
{
    class Bot;
}


void registerStartHandler(
    TgBot::Bot& bot,
    UserRepository& userRepository
);
