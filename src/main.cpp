
#include <iostream>
#include <cstdlib>
#include <string>
#include <memory>

#include <tgbot/tgbot.h>


int main()
{
    std::string token{ std::getenv("TELEGRAM_BOT_TOKEN") };
    
    if (token.empty())
    {
        std::cerr << "Error: Telegram token not found!" << std::endl;
        return 1;
    }
    
    try
    {
        TgBot::Bot bot{ token };

        bot.getEvents().onCommand(
            "start",
            [&bot](std::shared_ptr<TgBot::Message> message)
            {
                bot.getApi().sendMessage(
                    message->chat->id,
                    "Привет я ToshWords! \nЯ помогу тебе изучать англиские слова."
                );
            }
        );

        bot.getEvents().onCommand(
            "id",
            [&bot](std::shared_ptr<TgBot::Message> message)
            {
                bot.getApi().sendMessage(
                    message->chat->id,
                    "Ваш id: " + std::to_string(message->from->id)
                );
            }
        );

        bot.getEvents().onCommand(
            "help",
            [&bot](std::shared_ptr<TgBot::Message> message)
            {
                bot.getApi().sendMessage(
                    message->chat->id,
                    "Для запуска бота введи \"/start\" \n"
                    "Для помощи введи \"/help\" \n"
                    "Узнать свой id \"/id\" \n"
                );
            }
        );

        const auto me{ bot.getApi().getMe() };
        std::cout << "Bot started: " << me->username.value_or("not found") << std::endl;

        TgBot::TgLongPoll longPoll{ bot };
        longPoll.startLoop();
    }
    catch (const TgBot::TgException& e)
    {
        std::cerr << "Telegram error: " << e.what() << std::endl;
    }
}