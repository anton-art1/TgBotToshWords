
#include <tgbot/tgbot.h>

#include <memory>
#include <unordered_map>

#include "callbackQuery.h"
#include "callbackLogic.h"
#include "../keyboards/keyboards.h"
#include "../misc/sendMessage.h"
#include "../repositories/wordRepository.h"

namespace
{
    std::string escapeHtml(const std::string& text)
    {
        std::string escaped;
        escaped.reserve(text.size());

        for (const char character : text)
        {
            switch (character)
            {
                case '&':
                    escaped += "&amp;";
                    break;
                case '<':
                    escaped += "&lt;";
                    break;
                case '>':
                    escaped += "&gt;";
                    break;
                default:
                    escaped += character;
                    break;
            }
        }

        return escaped;
    }

    void sendCallbackResult(
        TgBot::Bot& bot,
        int64_t chatId,
        const std::string& data,
        const CallbackResult& result,
        const std::optional<Level>& userLevel,
        int64_t userId,
        WordRepository& wordRepository,
        std::unordered_map<int64_t, Word>& pendingReviewWords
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

                wordRepository.markWordAsStudied(userId, word->word);
                std::string translations;
                for (const auto& translation : word->translations)
                {
                    if (!translations.empty())
                    {
                        translations += ", ";
                    }
                    translations += translation;
                }

                TgBot::SendMessageArgs args{
                    .chatId = chatId,
                    .text =
                        "<b>Новое слово:</b> " +
                        escapeHtml(word->word) +
                        "\n\n<b>Транскрипция:</b> " +
                        escapeHtml(word->transcription) +
                        "\n<b>Переводы:</b> " +
                        escapeHtml(translations) +
                        "\n<b>Уровень:</b> " +
                        levelToString(word->level),
                    .parseMode = "HTML"
                };
                bot.getApi().sendMessage(args);
                sendMenu(
                    bot,
                    chatId,
                    "Выбери действие:",
                    createStudyModeKeyboard()
                );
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
                if (!word)
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Пока нет слов для повторения."
                    );
                    break;
                }
                if (word->translations.empty())
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Для этого слова нет сохранённого перевода."
                    );
                    break;
                }

                pendingReviewWords.insert_or_assign(userId, *word);
                sendMenu(
                    bot,
                    chatId,
                    "Слово для повторения: " + word->word +
                        "\nВведите перевод слова в чат, чтобы проверить себя.",
                    createStudyReviewKeyboard()
                );
                break;
            }
            case CallbackAction::StudyOldSurrender:
            {
                const auto pending{ pendingReviewWords.find(userId) };
                if (pending != pendingReviewWords.end())
                {
                    std::string translations;
                    for (const auto& translation : pending->second.translations)
                    {
                        if (!translations.empty())
                        {
                            translations += ", ";
                        }
                        translations += translation;
                    }

                    bot.getApi().sendMessage(
                        chatId,
                        "Правильный перевод: " + translations
                    );
                    pendingReviewWords.erase(pending);
                }
                else
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Повторение уже завершено."
                    );
                }

                sendMenu(
                    bot,
                    chatId,
                    "Выбери режим изучения слов:",
                    createStudyModeKeyboard()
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
        WordRepository& wordRepository,
        std::unordered_map<int64_t, Word>& pendingReviewWords
    )
    {
        std::optional<UserState> userState{
            userRepository.findState(userId)
        };
        const auto previousState{ userState };

        std::optional<Level> userLevel{
            userRepository.findLevel(userId)
        };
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

        if (result.action != CallbackAction::StudyOldSurrender)
        {
            pendingReviewWords.erase(userId);
        }
        sendCallbackResult(
            bot,
            chatId,
            data,
            result,
            userLevel,
            userId,
            wordRepository,
            pendingReviewWords
        );
    }
}

void registerCallbackQueryHandler(
    TgBot::Bot& bot,
    UserRepository& userRepository,
    WordRepository& wordRepository
)
{
    auto pendingReviewWords{
        std::make_shared<std::unordered_map<int64_t, Word>>()
    };

    bot.getEvents().onCallbackQuery(
        [&bot, &userRepository, &wordRepository, pendingReviewWords](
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
                wordRepository,
                *pendingReviewWords
            );
        }
    );

    bot.getEvents().onAnyMessage(
        [&bot, pendingReviewWords](std::shared_ptr<TgBot::Message> message)
        {
            if (!message->from || !message->chat)
            {
                return;
            }
            if (!message->text)
            {
                return;
            }

            const int64_t userId{ static_cast<int64_t>(message->from->id) };
            const auto pending{ pendingReviewWords->find(userId) };
            if (pending == pendingReviewWords->end())
            {
                return;
            }

            if (message->text->starts_with('/'))
            {
                pendingReviewWords->erase(pending);
                return;
            }

            const Word word{ pending->second };
            const bool correct{
                matchesTranslation(*message->text, word.translations)
            };

            if (!correct)
            {
                bot.getApi().sendMessage(
                    static_cast<int64_t>(message->chat->id),
                    "Неправильно. Попробуй ещё раз."
                );
                return;
            }

            pendingReviewWords->erase(pending);

            std::string translations;
            for (const auto& translation : word.translations)
            {
                if (!translations.empty())
                {
                    translations += ", ";
                }
                translations += translation;
            }
            bot.getApi().sendMessage(
                static_cast<int64_t>(message->chat->id),
                "Правильно! Перевод: " + translations
            );
            sendMenu(
                bot,
                static_cast<int64_t>(message->chat->id),
                "Выбери действие:",
                createStudyModeKeyboard()
            );
        }
    );
}
