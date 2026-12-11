
#include <iostream>
#include <cstdlib>
#include <memory>
#include <string>

#include <tgbot/tgbot.h>

#include "handlers/start.h"
#include "handlers/callbackQuery.h"
#include "database/database.h"
#include "repositories/userRepository.h"
#include "repositories/wordRepository.h"


int main()
{
    Database database{ "users.db" };
    UserRepository userRepository{ database.handle() };
    WordRepository wordRepository{ database.handle() };


    const char* tokenEnv{ std::getenv("TELEGRAM_BOT_TOKEN") };

    if (tokenEnv == nullptr || *tokenEnv == '\0')
    {
        std::cerr << "Error: Telegram token not found!" << std::endl;
        return 1;
    }

    const std::string token{ tokenEnv };

    try
    {
        TgBot::Bot bot{ token };

        registerStartHandler(bot, userRepository);
        registerCallbackQueryHandler(
            bot,
            userRepository,
            wordRepository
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
