
#include <iostream>
#include <cstdlib>
#include <charconv>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include <tgbot/tgbot.h>

#include "handlers/start.h"
#include "handlers/callbackQuery.h"
#include "handlers/supportTickets.h"
#include "database/database.h"
#include "repositories/userRepository.h"
#include "repositories/supportTicketRepository.h"
#include "repositories/irregularVerbRepository.h"
#include "repositories/wordRepository.h"


int main()
{
    Database database{ "users.db" };
    
    UserRepository userRepository{ database.handle() };
    SupportTicketRepository supportTicketRepository{ database.handle() };
    IrregularVerbRepository irregularVerbRepository{ database.handle() };
    WordRepository wordRepository{ database.handle() };


    const char* tokenEnv{ std::getenv("TELEGRAM_BOT_TOKEN") };

    if (tokenEnv == nullptr || *tokenEnv == '\0')
    {
        std::cerr << "Error: Telegram token not found!" << std::endl;
        return 1;
    }

    const std::string token{ tokenEnv };
    std::optional<int64_t> adminId;
    const char* adminIdEnv{ std::getenv("TELEGRAM_ADMIN_ID") };
    if (adminIdEnv != nullptr && *adminIdEnv != '\0')
    {
        int64_t parsedAdminId{};
        const char* end{ adminIdEnv + std::char_traits<char>::length(adminIdEnv) };
        const auto [parsedEnd, error]{
            std::from_chars(adminIdEnv, end, parsedAdminId)
        };
        if (error != std::errc{} || parsedEnd != end || parsedAdminId <= 0)
        {
            std::cerr << "Error: TELEGRAM_ADMIN_ID must be a positive integer."
                      << std::endl;
            return 1;
        }
        adminId = parsedAdminId;
    }

    try
    {
        TgBot::Bot bot{ token };

        registerStartHandler(bot, userRepository);
        registerSupportTicketHandler(
            bot,
            supportTicketRepository,
            adminId
        );
        registerCallbackQueryHandler(
            bot,
            userRepository,
            wordRepository,
            supportTicketRepository,
            irregularVerbRepository,
            adminId
        );

        const auto me{ bot.getApi().getMe() };

        std::cout
            << "Bot started: "
            << me->username.value_or("not found")
            << std::endl;

        TgBot::TgLongPoll longPoll{ bot };
        longPoll.startLoop();
    }
    catch (const TgBot::TgException& e)
    {
        std::cerr << "Telegram error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
