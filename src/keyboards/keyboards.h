
#pragma once


#include <tgbot/tgbot.h>
#include <vector>


TgBot::InlineKeyboardMarkup::Ptr createLevelMethodKeyboard();
TgBot::InlineKeyboardMarkup::Ptr createLevelTestKeyboard(
    std::size_t questionIndex,
    const std::vector<std::string>& options
);


TgBot::InlineKeyboardMarkup::Ptr createLevelKeyboard();


TgBot::InlineKeyboardMarkup::Ptr createMainMenu();

TgBot::InlineKeyboardMarkup::Ptr createSettingsKeyboard(bool isAdmin = false);

TgBot::InlineKeyboardMarkup::Ptr createSettingsLevelKeyboard();


TgBot::InlineKeyboardMarkup::Ptr createStudyModeKeyboard();


TgBot::InlineKeyboardMarkup::Ptr createStudyReviewKeyboard();
TgBot::InlineKeyboardMarkup::Ptr createIrregularVerbPracticeKeyboard();
#pragma once
