#include <tgbot/tgbot.h>

#include "callbackQuery.h"
#include "callbackLogic.h"
#include "../keyboards/keyboards.h"
#include "../misc/sendMessage.h"

namespace
{
    void sendCallbackResult(
        TgBot::Bot& bot,
        int64_t chatId,
        const std::string& data,
        const CallbackResult& result,
        const std::optional<Level>& userLevel
    )
    {
        switch (result.action)
        {
            case CallbackAction::StartRequired:
                bot.getApi().sendMessage(
                    chatId,
                    "Сначала отправь команду /start."
                );
                break;
            case CallbackAction::LevelTestUnavailable:
                bot.getApi().sendMessage(
                    chatId,
                    "Тест на определение уровня пока в разработке."
                );
                break;
            case CallbackAction::ShowLevelOptions:
                sendMenu(
                    bot,
                    chatId,
                    "Выбери свой уровень английского:",
                    createLevelKeyboard()
                );
                break;
            case CallbackAction::LevelSelected:
                sendMenu(
                    bot,
                    chatId,
                    "Отлично!\n"
                    "Твой уровень английского: " +
                        levelToString(userLevel.value()) +
                    "\nТеперь можно приступать к изучению слов!",
                    createMainMenu()
                );
                break;
            case CallbackAction::InvalidLevel:
                bot.getApi().sendMessage(chatId, result.detail);
                break;
            case CallbackAction::ChooseLevelMethodFirst:
                bot.getApi().sendMessage(
                    chatId,
                    "Сначала выбери способ определения уровня."
                );
                break;
            case CallbackAction::ChooseLevelFirst:
                bot.getApi().sendMessage(
                    chatId,
                    "Сначала выбери свой уровень английского."
                );
                break;
            case CallbackAction::Study:
                bot.getApi().sendMessage(
                    chatId,
                    "Раздел изучения слов пока в разработке."
                );
                break;
            case CallbackAction::AddWord:
                bot.getApi().sendMessage(
                    chatId,
                    "Добавление слов пока в разработке."
                );
                break;
            case CallbackAction::Statistics:
            {
                const std::string levelText{
                    userLevel
                        ? "\nВаш Уровень английского: " +
                            levelToString(*userLevel)
                        : ""
                };
                bot.getApi().sendMessage(
                    chatId,
                    "Статистика пока в разработке." + levelText
                );
                break;
            }
            case CallbackAction::Settings:
                bot.getApi().sendMessage(
                    chatId,
                    "Настройки пока в разработке."
                );
                break;
            case CallbackAction::Unknown:
                bot.getApi().sendMessage(
                    chatId,
                    "Неизвестная команда: " + data
                );
                break;
        }
    }

    void routeCallbackQuery(
        TgBot::Bot& bot,
        int64_t userId,
        int64_t chatId,
        const std::string& data,
        std::unordered_map<int64_t, UserState>& userStates,
        std::unordered_map<int64_t, Level>& userLevels
    )
    {
        std::optional<UserState> userState;
        if (const auto stateIt{ userStates.find(userId) };
            stateIt != userStates.end())
        {
            userState = stateIt->second;
        }

        std::optional<Level> userLevel;
        if (const auto levelIt{ userLevels.find(userId) };
            levelIt != userLevels.end())
        {
            userLevel = levelIt->second;
        }

        const auto result{ processCallback(userState, userLevel, data) };

        if (userState)
        {
            userStates[userId] = *userState;
        }
        if (userLevel)
        {
            userLevels[userId] = *userLevel;
        }

        sendCallbackResult(bot, chatId, data, result, userLevel);
    }
}

void registerCallbackQueryHandler(
    TgBot::Bot& bot,
    std::unordered_map<int64_t, UserState>& userStates,
    std::unordered_map<int64_t, Level>& userLevels
)
{
    bot.getEvents().onCallbackQuery(
        [&bot, &userStates, &userLevels](
            std::shared_ptr<TgBot::CallbackQuery> query
        )
        {
            const int64_t userId{ static_cast<int64_t>(query->from->id) };
            const int64_t chatId{ userId };

            bot.getApi().answerCallbackQuery(query->id);

            if (!query->data)
            {
                bot.getApi().sendMessage(chatId, "Неизвестная команда.");
                return;
            }

            routeCallbackQuery(
                bot,
                userId,
                chatId,
                *query->data,
                userStates,
                userLevels
            );
        }
    );
}
