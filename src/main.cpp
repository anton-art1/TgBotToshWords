
#include <iostream>
#include <cstdlib>
#include <memory>
#include <string>
#include <unordered_map>
#include <cstdint>

#include <tgbot/tgbot.h>

#include "handlers/start.h"
#include "handlers/callbackQuery.h"
#include "keyboards/keyboards.h"
#include "misc/level.h"


int main()
{
    std::unordered_map<int64_t, UserState> userStates;
    std::unordered_map<int64_t, Level> userLevels;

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

        registerStartHandler(bot, userStates);
        registerCallbackQueryHandler(bot, userStates, userLevels);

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
