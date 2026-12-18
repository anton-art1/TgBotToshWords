
#include <tgbot/tgbot.h>

#include "start.h"
#include "../keyboards/keyboards.h"


void registerStartHandler(
    TgBot::Bot& bot,
    UserRepository& userRepository
)
{
    bot.getEvents().onCommand(
        "start",
        [&bot, &userRepository](std::shared_ptr<TgBot::Message> message)
        {
            const int64_t userId{
                static_cast<int64_t>(message->from->id)
            };

            userRepository.saveState(
                userId,
                UserState::ChoosingLevelMethod
            );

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
