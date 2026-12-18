
#include <tgbot/tgbot.h>

#include <memory>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "callbackQuery.h"
#include "callbackLogic.h"
#include "../keyboards/keyboards.h"
#include "../misc/sendMessage.h"
#include "supportTickets.h"
#include "../repositories/wordRepository.h"
#include "../repositories/irregularVerbRepository.h"


namespace
{
    struct LevelTestProgress
    {
        std::size_t questionIndex{};
        std::size_t score{};
    };

    struct IrregularVerbProgress
    {
        std::size_t verbIndex{};
        bool answered{};
    };

    struct LevelTestQuestion
    {
        std::string text;
        std::vector<std::string> options;
        std::size_t correctOption{};
    };

    const std::array<LevelTestQuestion, 6>& levelTestQuestions()
    {
        static const std::array<LevelTestQuestion, 6> questions{ {
            {
                "1. Выбери перевод слова \"cat\".",
                { "кошка", "машина", "книга", "окно" },
                0
            },
            {
                "2. Какое предложение написано правильно?",
                { "She have a dog.", "She has a dog.", "She having a dog.", "She are dog." },
                1
            },
            {
                "3. Заполни пропуск: If I _____ more time, I would travel.",
                { "have", "will have", "had", "has" },
                2
            },
            {
                "4. Выбери подходящую фразу: The meeting was _____ by the manager.",
                { "postpone", "postponed", "postponing", "postpones" },
                1
            },
            {
                "5. Выбери значение слова \"inevitable\".",
                { "неизбежный", "неясный", "необычный", "случайный" },
                0
            },
            {
                "6. Какая фраза использует условное наклонение смешанного типа?",
                { "If I studied, I would know.", "If I had studied, I would know now.", "If I study, I know.", "I had studied yesterday." },
                1
            }
        } };
        return questions;
    }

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

    std::string_view trim(std::string_view value)
    {
        const auto first{ value.find_first_not_of(" \t\n\r") };
        if (first == std::string_view::npos)
        {
            return {};
        }

        const auto last{ value.find_last_not_of(" \t\n\r") };
        return value.substr(first, last - first + 1);
    }

    std::vector<std::string> splitTranslations(std::string_view value)
    {
        std::vector<std::string> translations;
        while (true)
        {
            const auto separator{ value.find(';') };
            const auto translation{ trim(value.substr(0, separator)) };
            if (!translation.empty())
            {
                translations.emplace_back(translation);
            }

            if (separator == std::string_view::npos)
            {
                break;
            }
            value.remove_prefix(separator + 1);
        }

        return translations;
    }

    std::optional<Word> parseUserWord(std::string_view input, Level level)
    {
        const auto firstSeparator{ input.find('|') };
        if (firstSeparator == std::string_view::npos)
        {
            return std::nullopt;
        }

        const auto secondSeparator{ input.find('|', firstSeparator + 1) };
        if (secondSeparator == std::string_view::npos)
        {
            return std::nullopt;
        }

        const auto word{ trim(input.substr(0, firstSeparator)) };
        const auto transcription{
            trim(input.substr(firstSeparator + 1, secondSeparator - firstSeparator - 1))
        };
        auto translations{
            splitTranslations(input.substr(secondSeparator + 1))
        };
        if (word.empty() || translations.empty())
        {
            return std::nullopt;
        }

        return Word{
            .word = std::string{ word },
            .transcription = std::string{ transcription },
            .translations = std::move(translations),
            .level = level
        };
    }

    void sendIrregularVerbPrompt(
        TgBot::Bot& bot,
        int64_t userId,
        int64_t chatId,
        IrregularVerbRepository& repository,
        IrregularVerbProgress& progress,
        std::string prefix = {}
    )
    {
        const std::vector<IrregularVerb> verbs{ repository.listAll() };
        if (verbs.empty())
        {
            bot.getApi().sendMessage(
                chatId,
                "Список неправильных глаголов пока пуст."
            );
            return;
        }

        const bool completed{ progress.verbIndex >= verbs.size() };
        if (completed)
        {
            progress.verbIndex = 0;
        }
        const IrregularVerb& verb{ verbs.at(progress.verbIndex) };
        const bool firstTime{ !repository.hasSeen(userId, verb.id) };
        progress.answered = firstTime;

        std::string text{
            (completed
                ? "Отлично, все глаголы пройдены! Начинаем сначала.\n\n"
                : std::move(prefix)) +
            "Неправильный глагол " +
            std::to_string(progress.verbIndex + 1) + " из " +
            std::to_string(verbs.size()) + "\n\n" +
            verb.baseForm + " — " + verb.translation
        };
        if (firstTime)
        {
            text += "\n\nФормы: " + verb.baseForm + " — " +
                verb.pastSimple + " — " + verb.pastParticiple;
        }
        else
        {
            text +=
                "\n\nНапиши Past Simple и Past Participle через запятую "
                "(например: went, gone).";
        }

        sendMenu(
            bot,
            chatId,
            text,
            createIrregularVerbPracticeKeyboard()
        );
        if (firstTime)
        {
            repository.markSeen(userId, verb.id);
        }
    }


    void sendCallbackResult(
        TgBot::Bot& bot,
        int64_t chatId,
        const std::string& data,
        const CallbackResult& result,
        const std::optional<Level>& userLevel,
        int64_t userId,
        WordRepository& wordRepository,
        SupportTicketRepository& supportTicketRepository,
        IrregularVerbRepository& irregularVerbRepository,
        std::optional<int64_t> adminId,
        std::unordered_map<int64_t, Word>& pendingReviewWords,
        std::unordered_map<int64_t, bool>& pendingAddWords,
        std::unordered_map<int64_t, LevelTestProgress>& levelTestProgress,
        std::unordered_map<int64_t, IrregularVerbProgress>&
            irregularVerbProgress
    )
    {
        const bool isAdmin{ adminId && userId == *adminId };
        switch (result.action)
        {
            case CallbackAction::StartRequired:
                bot.getApi().sendMessage(
                    chatId,
                    "Сначала отправь команду /start."
                );
                break;
            case CallbackAction::LevelTestStarted:
            {
                levelTestProgress.insert_or_assign(
                    userId,
                    LevelTestProgress{}
                );
                const auto& question{ levelTestQuestions().front() };
                sendMenu(
                    bot,
                    chatId,
                    "Тест на определение уровня.\n\n" + question.text,
                    createLevelTestKeyboard(0, question.options)
                );
                break;
            }
            case CallbackAction::LevelTestAnswer:
            {
                if (result.detail.starts_with("finished:"))
                {
                    const auto levelText{
                        result.detail.substr(result.detail.find(':') + 1)
                    };
                    levelTestProgress.erase(userId);
                    sendMenu(
                        bot,
                        chatId,
                        "Тест завершён.\nТвой уровень английского: " +
                            levelText,
                        createMainMenu()
                    );
                    break;
                }

                if (result.detail.starts_with("next:"))
                {
                    const auto indexText{
                        result.detail.substr(result.detail.find(':') + 1)
                    };
                    const std::size_t index{
                        static_cast<std::size_t>(std::stoull(indexText))
                    };
                    const auto& question{ levelTestQuestions().at(index) };
                    sendMenu(
                        bot,
                        chatId,
                        "Тест на определение уровня.\n\n" + question.text,
                        createLevelTestKeyboard(index, question.options)
                    );
                }
                break;
            }
            case CallbackAction::LevelTestCancelled:
                sendMenu(
                    bot,
                    chatId,
                    "Тест отменён. Выбери способ определения уровня:",
                    createLevelMethodKeyboard()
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
                    "Твой уровень английского: " +
                        levelToString(userLevel.value()),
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
            case CallbackAction::MainMenu:
            {
                sendMenu(
                    bot,
                    chatId,
                    "Главное меню:",
                    createMainMenu()
                );
                break;
            }
            case CallbackAction::AddWord:
                if (!userLevel)
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Сначала выбери свой уровень английского."
                    );
                    break;
                }
                pendingAddWords.insert_or_assign(userId, true);
                {
                    TgBot::SendMessageArgs args{
                        .chatId = chatId,
                        .text =
                            "Отправь слово одной строкой в формате:\n"
                            "<code>слово | транскрипция | перевод; ещё перевод</code>\n"
                            "Транскрипцию можно оставить пустой. Уровень будет " +
                                levelToString(*userLevel) +
                            ". Для отмены отправь /cancel.",
                        .parseMode = "HTML"
                    };
                    bot.getApi().sendMessage(args);
                }
                break;
            case CallbackAction::Statistics:
            {
                if (!userLevel)
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Сначала выбери свой уровень английского."
                    );
                    break;
                }

                const WordStatistics statistics{
                    wordRepository.getStatistics(userId, *userLevel)
                };
                sendMenu(
                    bot,
                    chatId,
                    "Статистика\n"
                    "Уровень английского: " + levelToString(*userLevel) +
                    "\nИзучено слов: " + std::to_string(statistics.studied) +
                    "\nОсталось изучить: " + std::to_string(statistics.unstudied) +
                    "\nВсего доступно: " + std::to_string(statistics.total),
                    createMainMenu()
                );
                break;
            }
            case CallbackAction::Settings:
                sendMenu(
                    bot,
                    chatId,
                    "Настройки:",
                    createSettingsKeyboard(isAdmin)
                );
                break;
            case CallbackAction::SettingsChangeLevel:
                sendMenu(
                    bot,
                    chatId,
                    "Выбери новый уровень английского:",
                    createSettingsLevelKeyboard()
                );
                break;
            case CallbackAction::SettingsCancelLevel:
                sendMenu(
                    bot,
                    chatId,
                    "Настройки:",
                    createSettingsKeyboard(isAdmin)
                );
                break;
            case CallbackAction::SettingsSupport:
                sendMenu(
                    bot,
                    chatId,
                    "Чтобы создать обращение, отправь команду "
                    "/help текст обращения.",
                    createSettingsKeyboard(isAdmin)
                );
                break;
            case CallbackAction::SettingsMyTickets:
                sendSupportTicketList(
                    bot,
                    supportTicketRepository,
                    userId,
                    chatId,
                    false
                );
                break;
            case CallbackAction::SettingsAllTickets:
                if (!isAdmin)
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Эта команда доступна только администратору."
                    );
                    break;
                }
                sendSupportTicketList(
                    bot,
                    supportTicketRepository,
                    userId,
                    chatId,
                    true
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
            case CallbackAction::StudyIrregularVerbs:
                irregularVerbProgress.insert_or_assign(
                    userId,
                    IrregularVerbProgress{}
                );
                sendIrregularVerbPrompt(
                    bot,
                    userId,
                    chatId,
                    irregularVerbRepository,
                    irregularVerbProgress.at(userId)
                );
                break;
            case CallbackAction::IrregularVerbNext:
            {
                const auto progress{ irregularVerbProgress.find(userId) };
                if (progress == irregularVerbProgress.end())
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Сначала начни изучение неправильных глаголов."
                    );
                    break;
                }

                ++progress->second.verbIndex;
                sendIrregularVerbPrompt(
                    bot,
                    userId,
                    chatId,
                    irregularVerbRepository,
                    progress->second
                );
                break;
            }
            case CallbackAction::IrregularVerbCancel:
                irregularVerbProgress.erase(userId);
                sendMenu(
                    bot,
                    chatId,
                    "Изучение неправильных глаголов завершено.",
                    createMainMenu()
                );
                break;
        }
    }

    void routeCallbackQuery(
        TgBot::Bot& bot,
        int64_t userId,
        int64_t chatId,
        const std::string& data,
        UserRepository& userRepository,
        WordRepository& wordRepository,
        SupportTicketRepository& supportTicketRepository,
        IrregularVerbRepository& irregularVerbRepository,
        std::optional<int64_t> adminId,
        std::unordered_map<int64_t, Word>& pendingReviewWords,
        std::unordered_map<int64_t, bool>& pendingAddWords,
        std::unordered_map<int64_t, LevelTestProgress>& levelTestProgress,
        std::unordered_map<int64_t, IrregularVerbProgress>&
            irregularVerbProgress
    )
    {
        std::optional<UserState> userState{
            userRepository.findState(userId)
        };
        const auto previousState{ userState };

        std::optional<Level> userLevel{
            userRepository.findLevel(userId)
        };
        const auto previousUserLevel{ userLevel };
        auto result{ processCallback(userState, userLevel, data) };

        if (result.action == CallbackAction::LevelTestAnswer)
        {
            const std::string prefix{ "level_test_answer:" };
            const auto firstSeparator{ data.find(':', prefix.size()) };
            if (
                data.starts_with(prefix) &&
                firstSeparator != std::string::npos
            )
            {
                const auto progressIt{ levelTestProgress.find(userId) };
                if (progressIt != levelTestProgress.end())
                {
                    try
                    {
                        const std::size_t answeredIndex{
                            static_cast<std::size_t>(
                                std::stoull(data.substr(
                                    prefix.size(),
                                    firstSeparator - prefix.size()
                                ))
                            )
                        };
                        const std::size_t selectedOption{
                            static_cast<std::size_t>(
                                std::stoull(data.substr(firstSeparator + 1))
                            )
                        };

                        if (
                            answeredIndex == progressIt->second.questionIndex &&
                            selectedOption < levelTestQuestions()
                                .at(answeredIndex).options.size()
                        )
                        {
                            if (
                                selectedOption ==
                                levelTestQuestions()
                                    .at(answeredIndex).correctOption
                            )
                            {
                                ++progressIt->second.score;
                            }
                            ++progressIt->second.questionIndex;

                            if (
                                progressIt->second.questionIndex <
                                levelTestQuestions().size()
                            )
                            {
                                result.detail =
                                    "next:" +
                                    std::to_string(
                                        progressIt->second.questionIndex
                                    );
                            }
                            else
                            {
                                Level resultLevel;
                                if (progressIt->second.score <= 1)
                                {
                                    resultLevel = Level::A1;
                                }
                                else if (progressIt->second.score == 2)
                                {
                                    resultLevel = Level::A2;
                                }
                                else if (progressIt->second.score == 3)
                                {
                                    resultLevel = Level::B1;
                                }
                                else if (progressIt->second.score == 4)
                                {
                                    resultLevel = Level::B2;
                                }
                                else if (progressIt->second.score == 5)
                                {
                                    resultLevel = Level::C1;
                                }
                                else
                                {
                                    resultLevel = Level::C2;
                                }

                                userLevel = resultLevel;
                                userState = UserState::MainMenu;
                                result.detail =
                                    "finished:" + levelToString(resultLevel);
                            }
                        }
                    }
                    catch (const std::exception&)
                    {
                        result.detail =
                            "next:" +
                            std::to_string(progressIt->second.questionIndex);
                    }
                }
            }
        }

        if (
            (
                result.action == CallbackAction::LevelSelected ||
                result.detail.starts_with("finished:")
            ) &&
            userLevel
        )
        {
            userRepository.saveLevel(userId, *userLevel);
            if (previousUserLevel && *previousUserLevel != *userLevel)
            {
                wordRepository.markWordsBelowLevelAsStudied(
                    userId,
                    *userLevel
                );
            }
        }

        if (userState && userState != previousState)
        {
            userRepository.saveState(userId, *userState);
        }

        if (result.action != CallbackAction::StudyOldSurrender)
        {
            pendingReviewWords.erase(userId);
        }
        if (result.action != CallbackAction::AddWord)
        {
            pendingAddWords.erase(userId);
        }
        if (
            result.action != CallbackAction::StudyIrregularVerbs &&
            result.action != CallbackAction::IrregularVerbNext &&
            result.action != CallbackAction::IrregularVerbCancel
        )
        {
            irregularVerbProgress.erase(userId);
        }
        sendCallbackResult(
            bot,
            chatId,
            data,
            result,
            userLevel,
            userId,
            wordRepository,
            supportTicketRepository,
            irregularVerbRepository,
            adminId,
            pendingReviewWords,
            pendingAddWords,
            levelTestProgress,
            irregularVerbProgress
        );
    }
}

void registerCallbackQueryHandler(
    TgBot::Bot& bot,
    UserRepository& userRepository,
    WordRepository& wordRepository,
    SupportTicketRepository& supportTicketRepository,
    IrregularVerbRepository& irregularVerbRepository,
    std::optional<int64_t> adminId
)
{
    auto pendingReviewWords{
        std::make_shared<std::unordered_map<int64_t, Word>>()
    };
    auto pendingAddWords{
        std::make_shared<std::unordered_map<int64_t, bool>>()
    };
    auto levelTestProgress{
        std::make_shared<std::unordered_map<int64_t, LevelTestProgress>>()
    };
    auto irregularVerbProgress{
        std::make_shared<
            std::unordered_map<int64_t, IrregularVerbProgress>
        >()
    };

    bot.getEvents().onCallbackQuery(
        [&bot, &userRepository, &wordRepository, &supportTicketRepository, &irregularVerbRepository, adminId, pendingReviewWords, pendingAddWords, levelTestProgress, irregularVerbProgress](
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
                supportTicketRepository,
                irregularVerbRepository,
                adminId,
                *pendingReviewWords,
                *pendingAddWords,
                *levelTestProgress,
                *irregularVerbProgress
            );
        }
    );

    bot.getEvents().onAnyMessage(
        [&bot, &userRepository, &wordRepository, &irregularVerbRepository, pendingReviewWords, pendingAddWords, levelTestProgress, irregularVerbProgress](
            std::shared_ptr<TgBot::Message> message
        )
        {
            if (!message->from || !message->chat)
            {
                return;
            }
            if (!message->text)
            {
                return;
            }
            if (isSupportTicketCommand(*message->text))
            {
                return;
            }

            const int64_t userId{ static_cast<int64_t>(message->from->id) };
            const int64_t chatId{ static_cast<int64_t>(message->chat->id) };
            const auto state{ userRepository.findState(userId) };
            if (
                state &&
                *state == UserState::TakingLevelTest
            )
            {
                if (message->text->starts_with("/cancel"))
                {
                    levelTestProgress->erase(userId);
                    userRepository.saveState(
                        userId,
                        UserState::ChoosingLevelMethod
                    );
                    sendMenu(
                        bot,
                        chatId,
                        "Тест отменён. Выбери способ определения уровня:",
                        createLevelMethodKeyboard()
                    );
                    return;
                }

                bot.getApi().sendMessage(
                    chatId,
                    "Выбери один из вариантов на клавиатуре."
                );
                return;
            }

            const auto irregularProgress{
                irregularVerbProgress->find(userId)
            };
            if (irregularProgress != irregularVerbProgress->end())
            {
                if (*message->text == "/cancel")
                {
                    irregularVerbProgress->erase(irregularProgress);
                    sendMenu(
                        bot,
                        chatId,
                        "Изучение неправильных глаголов завершено.",
                        createMainMenu()
                    );
                    return;
                }

                if (message->text->starts_with('/'))
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Чтобы завершить практику, отправь /cancel."
                    );
                    return;
                }

                if (irregularProgress->second.answered)
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Нажми «Следующий глагол» или «Завершить»."
                    );
                    return;
                }

                if (message->text->starts_with('/'))
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Чтобы завершить практику, отправь /cancel."
                    );
                    return;
                }

                if (irregularProgress->second.answered)
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Нажми «Следующий глагол» или «Завершить»."
                    );
                    return;
                }

                const std::vector<IrregularVerb> verbs{
                    irregularVerbRepository.listAll()
                };
                if (verbs.empty())
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Список неправильных глаголов пока пуст."
                    );
                    irregularVerbProgress->erase(irregularProgress);
                    return;
                }
                if (irregularProgress->second.verbIndex >= verbs.size())
                {
                    irregularProgress->second.verbIndex = 0;
                }
                const IrregularVerb& verb{
                    verbs.at(irregularProgress->second.verbIndex)
                };
                const bool correct{
                    matchesIrregularVerbAnswer(
                        *message->text,
                        verb.pastSimple,
                        verb.pastParticiple
                    )
                };
                sendMenu(
                    bot,
                    chatId,
                    std::string{ correct ? "Правильно!" : "Не совсем." } +
                        "\n\nФормы: " + verb.baseForm + " — " +
                        verb.pastSimple + " — " +
                        verb.pastParticiple +
                        "\nЗначение: " + verb.translation,
                    createIrregularVerbPracticeKeyboard()
                );
                irregularProgress->second.answered = true;
                return;
            }

            const auto pendingAdd{ pendingAddWords->find(userId) };
            if (pendingAdd != pendingAddWords->end())
            {
                if (message->text->starts_with('/'))
                {
                    pendingAddWords->erase(pendingAdd);
                    bot.getApi().sendMessage(chatId, "Добавление слова отменено.");
                    return;
                }

                const auto level{ userRepository.findLevel(userId) };
                if (!level)
                {
                    pendingAddWords->erase(pendingAdd);
                    bot.getApi().sendMessage(
                        chatId,
                        "Не удалось найти твой уровень. Выбери его заново."
                    );
                    return;
                }

                const auto word{ parseUserWord(*message->text, *level) };
                if (!word)
                {
                    TgBot::SendMessageArgs args{
                        .chatId = chatId,
                        .text =
                            "Не удалось разобрать слово. Используй формат:\n"
                            "<code>слово | транскрипция | перевод; ещё перевод</code>",
                        .parseMode = "HTML"
                    };
                    bot.getApi().sendMessage(args);
                    return;
                }

                if (!wordRepository.addUserWord(userId, *word))
                {
                    pendingAddWords->erase(pendingAdd);
                    bot.getApi().sendMessage(
                        chatId,
                        "Это слово уже есть в твоём списке."
                    );
                    return;
                }

                pendingAddWords->erase(pendingAdd);
                bot.getApi().sendMessage(
                    chatId,
                    "Слово добавлено в твой список."
                );
                return;
            }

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
                    chatId,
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
                chatId,
                "Правильно! Перевод: " + translations
            );
            sendMenu(
                bot,
                chatId,
                "Выбери действие:",
                createStudyModeKeyboard()
            );
        }
    );
}
