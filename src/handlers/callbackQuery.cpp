#include <tgbot/tgbot.h>

#include "callbackQuery.h"
#include "callbackLogic.h"
#include "../keyboards/keyboards.h"
#include "../misc/sendMessage.h"
#include "../repositories/wordRepository.h"

namespace
{
    void sendCallbackResult(
        TgBot::Bot& bot,
        int64_t chatId,
        const std::string& data,
        const CallbackResult& result,
        const std::optional<Level>& userLevel,
        int64_t userId,
        WordRepository& wordRepository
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
            {
                sendMenu(
                    bot,
                    chatId,
                    "Выбери режим изучения слов:",
                    createStudyModeKeyboard()
                );
                break;
            }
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
            case CallbackAction::StudyNew:
            {
                if (!userLevel)
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Сначала выбери свой уровень английского."
                    );
                    break;
                }

                const auto word{
                    wordRepository.getRandomUnstudiedWord(userId, *userLevel)
                };
                if (!word)
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "На твоём уровне пока нет новых слов."
                    );
                    break;
                }

                wordRepository.markWordAsStudied(userId, *word);
                bot.getApi().sendMessage(chatId, "Новое слово: " + *word);
                break;
            }

            case CallbackAction::StudyOld:
            {
                if (!userLevel)
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Сначала выбери свой уровень английского."
                    );
                    break;
                }

                const auto word{
                    wordRepository.getRandomStudiedWord(userId, *userLevel)
                };
                bot.getApi().sendMessage(
                    chatId,
                    word
                        ? "Слово для повторения: " + *word
                        : "Пока нет слов для повторения."
                );
                break;
            }
        }
    }

    void routeCallbackQuery(
        TgBot::Bot& bot,
        int64_t userId,
        int64_t chatId,
        const std::string& data,
        UserRepository& userRepository,
        WordRepository& wordRepository
    )
    {
        std::optional<UserState> userState{
            userRepository.findState(userId)
        };
        const auto previousState{ userState };

        std::optional<Level> userLevel{ userRepository.findLevel(userId) };

        const auto result{ processCallback(userState, userLevel, data) };

        if (
            result.action == CallbackAction::LevelSelected &&
            userLevel
        )
        {
            userRepository.saveLevel(userId, *userLevel);
        }

        if (userState && userState != previousState)
        {
            userRepository.saveState(userId, *userState);
        }

        sendCallbackResult(
            bot,
            chatId,
            data,
            result,userLevel,
            userId,
            wordRepository
        );
    }
}

void registerCallbackQueryHandler(
    TgBot::Bot& bot,
    UserRepository& userRepository,
    WordRepository& wordRepository
)
{
    bot.getEvents().onCallbackQuery(
        [&bot, &userRepository, &wordRepository](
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
                userRepository,
                wordRepository
            );
        }
    );
}
