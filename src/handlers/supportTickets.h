
#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

#include "../repositories/supportTicketRepository.h"

namespace TgBot
{
    class Bot;
}


bool isSupportTicketCommand(std::string_view text);

void sendSupportTicketList(
    TgBot::Bot& bot,
    SupportTicketRepository& repository,
    int64_t userId,
    int64_t chatId,
    bool allTickets
);

void registerSupportTicketHandler(
    TgBot::Bot& bot,
    SupportTicketRepository& repository,
    std::optional<int64_t> adminId
);
