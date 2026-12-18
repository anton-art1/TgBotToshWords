
#include <tgbot/tgbot.h>

#include "sendMessage.h"
#include "../misc/sendMessage.h"

void sendMenu(
    TgBot::Bot& bot,
    int64_t chatId,
    const std::string& text,
    TgBot::InlineKeyboardMarkup::Ptr keyboard
)
{
    TgBot::SendMessageArgs args{
        .chatId = chatId,
        .text = text,
        .replyMarkup = keyboard
    };

    bot.getApi().sendMessage(args);
}
