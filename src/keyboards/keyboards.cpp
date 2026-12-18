
#include "keyboards.h"


namespace
{
    TgBot::InlineKeyboardButton::Ptr createButton(
        const std::string& text,
        const std::string& callbackData
    )
    {
        auto button{ std::make_shared<TgBot::InlineKeyboardButton>() };
        button->text = text;
        button->callbackData = callbackData;

        return button;
    }
}

TgBot::InlineKeyboardMarkup::Ptr createLevelMethodKeyboard()
{
    auto keyboard{ std::make_shared<TgBot::InlineKeyboardMarkup>() };
    keyboard->inlineKeyboard = {
        {
            createButton("Пройти тест", "level_test")
        },
        {
            createButton("Выбрать уровень самостоятельно", "level_manual")
        }
    };

    return keyboard;
}

TgBot::InlineKeyboardMarkup::Ptr createLevelTestKeyboard(
    std::size_t questionIndex,
    const std::vector<std::string>& options
)
{
    auto keyboard{ std::make_shared<TgBot::InlineKeyboardMarkup>() };
    keyboard->inlineKeyboard.clear();

    for (std::size_t index{}; index < options.size(); ++index)
    {
        keyboard->inlineKeyboard.push_back({
            createButton(
                options[index],
                "level_test_answer:" +
                    std::to_string(questionIndex) +
                    ":" +
                    std::to_string(index)
            )
        });
    }
    keyboard->inlineKeyboard.push_back({
        createButton("Отменить тест", "level_test_cancel")
    });

    return keyboard;
}


TgBot::InlineKeyboardMarkup::Ptr createLevelKeyboard()
{
    auto keyboard{ std::make_shared<TgBot::InlineKeyboardMarkup>() };
    keyboard->inlineKeyboard = {
        {
            createButton("A1 - Beginner", "level_A1"),
            createButton("A2 - Elementary", "level_A2")
        },
        {
            createButton("B1 - Intermediate", "level_B1"),
            createButton("B2 - Upper-Intermediate", "level_B2")
        },
        {
            createButton("C1 - Advanced", "level_C1"),
            createButton("C2 - Proficiency", "level_C2")
        }
    };

    return keyboard;
}


TgBot::InlineKeyboardMarkup::Ptr createMainMenu()
{
    auto keyboard{ std::make_shared<TgBot::InlineKeyboardMarkup>() };
    keyboard->inlineKeyboard = {
        {
            createButton("Изучать слова", "study")
        },
        {
            createButton("Изучать неправильные глаголы", "study_irregular_verbs")
        },
        {
            createButton("Добавить слово", "add_word")
        },
        {
            createButton("Статистика", "statistics"),
            createButton("Настройки", "settings")
        }
    };

    return keyboard;
}

TgBot::InlineKeyboardMarkup::Ptr createSettingsKeyboard(bool isAdmin)
{
    auto keyboard{ std::make_shared<TgBot::InlineKeyboardMarkup>() };
    keyboard->inlineKeyboard = {
        {
            createButton("Изменить уровень", "settings_change_level")
        },
        {
            createButton("Создать тикет", "settings_support")
        },
        {
            createButton("Смотреть свои тикеты", "settings_my_tickets")
        }
    };

    if (isAdmin)
    {
        keyboard->inlineKeyboard.push_back({
            createButton("Смотреть все тикеты", "settings_all_tickets")
        });
    }
    keyboard->inlineKeyboard.push_back({
        createButton("Назад", "main_menu")
    });

    return keyboard;
}


TgBot::InlineKeyboardMarkup::Ptr createSettingsLevelKeyboard()
{
    auto keyboard{ createLevelKeyboard() };
    keyboard->inlineKeyboard.push_back({
        createButton("Назад", "settings_cancel_level")
    });

    return keyboard;
}


TgBot::InlineKeyboardMarkup::Ptr createStudyModeKeyboard()
{
    auto keyboard = std::make_shared<TgBot::InlineKeyboardMarkup>();

    keyboard->inlineKeyboard = {
        {
            createButton("Новые слова", "study_new"),
            createButton("Старые слова", "study_old")
        },
        {
            createButton("Назад", "main_menu")
        }
    };

    return keyboard;
}


TgBot::InlineKeyboardMarkup::Ptr createStudyReviewKeyboard()
{
    auto keyboard = std::make_shared<TgBot::InlineKeyboardMarkup>();
    keyboard->inlineKeyboard = {
        {
            createButton("Сдаться", "study_old_surrender")
        }
    };

    return keyboard;
}


TgBot::InlineKeyboardMarkup::Ptr createIrregularVerbPracticeKeyboard()
{
    auto keyboard = std::make_shared<TgBot::InlineKeyboardMarkup>();
    keyboard->inlineKeyboard = {
        {
            createButton("Следующий глагол", "irregular_next")
        },
        {
            createButton("Завершить", "irregular_cancel")
        }
    };

    return keyboard;
}
