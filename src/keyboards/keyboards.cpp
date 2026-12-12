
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
            createButton("Добавить слово", "add_word")
        },
        {
            createButton("Статистика", "statistics"),
            createButton("Настройки", "settings")
        }
    };

    return keyboard;
}


TgBot::InlineKeyboardMarkup::Ptr createStudyModeKeyboard()
{
    auto keyboard = std::make_shared<TgBot::InlineKeyboardMarkup>();

    keyboard->inlineKeyboard = {
        {
            createButton("Новые слова", "study_new"),
            createButton("Старые слова", "study_old")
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
