#include <iostream>
#include <cstdlib>
#include <memory>
#include <string>
#include <unordered_map>
#include <cstdint>
#include <vector>

#include <tgbot/tgbot.h>

#include "keyboards/keyboards.h"


enum class UserState
{
    ChoosingLevelMethod,
    ChoosingLevel,
    TakingLevelTest,
    MainMenu
};


void sendMenu(
    TgBot::Bot& bot,
    int64_t chatId,
    const std::string& text,
    TgBot::InlineKeyboardMarkup::Ptr keyboard
)
{
    TgBot::SendMessageArgs args;
    args.chatId = chatId;
    args.text = text;
    args.replyMarkup = keyboard;

    bot.getApi().sendMessage(args);
}


int main()
{
    std::unordered_map<int64_t, UserState> userStates;
    std::unordered_map<int64_t, std::string> userLevels;

    const char* tokenEnv = std::getenv("TELEGRAM_BOT_TOKEN");

    if (tokenEnv == nullptr || *tokenEnv == '\0')
    {
        std::cerr << "Error: Telegram token not found!" << std::endl;
        return 1;
    }

    const std::string token{ tokenEnv };

    try
    {
        TgBot::Bot bot{ token };

        bot.getEvents().onCommand(
            "start",
            [&bot, &userStates](std::shared_ptr<TgBot::Message> message)
            {
                const int64_t userId{
                    static_cast<int64_t>(message->from->id)
                };

                userStates[userId] = UserState::ChoosingLevelMethod;

                sendMenu(
                    bot,
                    static_cast<int64_t>(message->chat->id),
                    "Привет! Я ToshWords.\n"
                    "Я помогу тебе изучать английские слова "
                    "и расширять словарный запас.\n"
                    "Для начала выбери, как хочешь определить свой уровень:",
                    createLevelMethodKeyboard()
                );
            }
        );


        bot.getEvents().onCallbackQuery(
            [&bot, &userStates, &userLevels](
                std::shared_ptr<TgBot::CallbackQuery> query
            )
            {
                const int64_t userId{
                    static_cast<int64_t>(query->from->id)
                };

                if (!query->data)
                {
                    bot.getApi().answerCallbackQuery(query->id);
                    return;
                }

                const std::string data{ *query->data };

                bot.getApi().answerCallbackQuery(query->id);

                // Для личного диалога chatId совпадает с userId.
                const int64_t chatId = userId;

                // Пользователь должен сначала запустить бота.
                const auto stateIt = userStates.find(userId);

                if (stateIt == userStates.end())
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Сначала отправь команду /start."
                    );
                    return;
                }


                if (data == "level_test")
                {
                    userStates[userId] = UserState::TakingLevelTest;

                    bot.getApi().sendMessage(
                        chatId,
                        "Тест на определение уровня пока в разработке."
                    );
                }
                else if (data == "level_manual")
                {
                    userStates[userId] = UserState::ChoosingLevel;

                    sendMenu(
                        bot,
                        chatId,
                        "Выбери свой уровень английского:",
                        createLevelKeyboard()
                    );
                }
                else if (data.starts_with("level_"))
                {
                    if (userStates[userId] != UserState::ChoosingLevel)
                    {
                        bot.getApi().sendMessage(
                            chatId,
                            "Сначала выбери способ определения уровня."
                        );
                        return;
                    }

                    const std::string level{ data.substr(6) };

                    // Проверяем, что выбран существующий уровень.
                    const std::vector<std::string> validLevels{
                        "A1", "A2", "B1", "B2", "C1", "C2"
                    };

                    bool isValidLevel = false;

                    for (const auto& validLevel : validLevels)
                    {
                        if (level == validLevel)
                        {
                            isValidLevel = true;
                            break;
                        }
                    }

                    if (!isValidLevel)
                    {
                        bot.getApi().sendMessage(
                            chatId,
                            "Неизвестный уровень английского."
                        );
                        return;
                    }

                    userLevels[userId] = level;
                    userStates[userId] = UserState::MainMenu;

                    sendMenu(
                        bot,
                        chatId,
                        "Отлично!\n"
                        "Твой уровень английского: " + level +
                        "\nТеперь можно приступать к изучению слов!",
                        createMainMenu()
                    );
                }
                else if (
                    data == "study" ||
                    data == "add_word" ||
                    data == "statistics" ||
                    data == "settings"
                )
                {
                    if (userStates[userId] != UserState::MainMenu)
                    {
                        bot.getApi().sendMessage(
                            chatId,
                            "Сначала выбери свой уровень английского."
                        );
                        return;
                    }

                    if (data == "study")
                    {
                        bot.getApi().sendMessage(
                            chatId,
                            "Раздел изучения слов пока в разработке."
                        );
                    }
                    else if (data == "add_word")
                    {
                        bot.getApi().sendMessage(
                            chatId,
                            "Добавление слов пока в разработке."
                        );
                    }
                    else if (data == "statistics")
                    {
                        bot.getApi().sendMessage(
                            chatId,
                            "Статистика пока в разработке." + userLevels[userId]
                        );
                    }
                    else if (data == "settings")
                    {
                        bot.getApi().sendMessage(
                            chatId,
                            "Настройки пока в разработке."
                        );
                    }
                }
                else
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Неизвестная команда: " + data
                    );
                }
            }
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