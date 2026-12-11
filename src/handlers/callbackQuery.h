
#pragma once

#include "../repositories/userRepository.h"
#include "../repositories/wordRepository.h"

namespace TgBot
{
    class Bot;
}


void registerCallbackQueryHandler(
    TgBot::Bot& bot,
    UserRepository& userRepository,
    WordRepository& wordRepository
);
