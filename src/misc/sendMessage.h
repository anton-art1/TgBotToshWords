
#include <cstdint>
#include <string>


namespace TgBot
{
    class Bot;
    class InlineKeyboardMarkup;
}


void sendMenu(
    TgBot::Bot& bot,
    int64_t chatId,
    const std::string& text,
    TgBot::InlineKeyboardMarkup::Ptr keyboard
);
