
#pragma once

#include "../repositories/userRepository.h"
#include "../repositories/supportTicketRepository.h"
#include "../repositories/irregularVerbRepository.h"
#include "../repositories/wordRepository.h"

namespace TgBot
{
    class Bot;
}


void registerCallbackQueryHandler(
    TgBot::Bot& bot,
    UserRepository& userRepository,
    WordRepository& wordRepository,
    SupportTicketRepository& supportTicketRepository,
    IrregularVerbRepository& irregularVerbRepository,
    std::optional<int64_t> adminId
);
