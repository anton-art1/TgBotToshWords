
#include <tgbot/tgbot.h>

#include "start.h"
#include "../keyboards/keyboards.h"


void registerStartHandler(
    TgBot::Bot& bot,
    std::unordered_map<int64_t, UserState>& userStates
)
{
    bot.getEvents().onCommand(
        "start",
        [&bot, &userStates](std::shared_ptr<TgBot::Message> message)
        {
            const int64_t userId{
                static_cast<int64_t>(message->from->id)
            };

            userStates[userId] = UserState::ChoosingLevelMethod;

            TgBot::SendMessageArgs args{
                .chatId = static_cast<int64_t>(message->chat->id),
                .text =
                    "Привет! Я ToshWords.\n"
                    "Я помогу тебе изучать английские слова "
                    "и расширять словарный запас.\n"
                    "Для начала выбери, как хочешь определить свой уровень:",
                .replyMarkup = createLevelMethodKeyboard()
            };
            bot.getApi().sendMessage(args);
        }
    );
}