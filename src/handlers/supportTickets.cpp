
#include "supportTickets.h"

#include <tgbot/tgbot.h>

#include <algorithm>
#include <charconv>
#include <string>
#include <string_view>
#include <vector>


namespace
{
    enum class SupportCommand
    {
        None,
        CreateTicket,
        ListTickets,
        ReplyToTicket
    };

    struct ParsedCommand
    {
        SupportCommand command{ SupportCommand::None };
        std::string_view arguments;
    };

    std::string_view trim(std::string_view text)
    {
        const auto first{ text.find_first_not_of(" \t\r\n") };
        if (first == std::string_view::npos)
        {
            return {};
        }

        const auto last{ text.find_last_not_of(" \t\r\n") };
        return text.substr(first, last - first + 1);
    }

    bool matchesCommand(std::string_view token, std::string_view name)
    {
        const std::string command{ "/" + std::string{name} };
        return token == command ||
            (token.starts_with(command) && token.size() > command.size() &&
             token[command.size()] == '@');
    }

    ParsedCommand parseCommand(std::string_view text)
    {
        const auto separator{ text.find_first_of(" \t\r\n") };
        const auto token{ text.substr(0, separator) };
        const auto arguments{
            separator == std::string_view::npos
                ? std::string_view{}
                : trim(text.substr(separator + 1))
        };

        if (matchesCommand(token, "help"))
        {
            return { SupportCommand::CreateTicket, arguments };
        }
        if (matchesCommand(token, "tickets"))
        {
            return { SupportCommand::ListTickets, arguments };
        }
        if (matchesCommand(token, "reply"))
        {
            return { SupportCommand::ReplyToTicket, arguments };
        }
        return {};
    }

    std::size_t utf8PrefixLength(std::string_view text, std::size_t limit)
    {
        std::size_t offset{};
        std::size_t count{};
        while (offset < text.size() && count < limit)
        {
            const auto first{ static_cast<unsigned char>(text[offset]) };
            std::size_t width{ 1 };
            if ((first & 0xE0) == 0xC0)
            {
                width = 2;
            }
            else if ((first & 0xF0) == 0xE0)
            {
                width = 3;
            }
            else if ((first & 0xF8) == 0xF0)
            {
                width = 4;
            }
            offset += std::min(width, text.size() - offset);
            ++count;
        }
        return offset;
    }

    void sendText(TgBot::Bot& bot, int64_t chatId, std::string text)
    {
        constexpr std::size_t maxCharactersPerMessage{ 1800 };
        while (!text.empty())
        {
            const std::size_t length{
                utf8PrefixLength(text, maxCharactersPerMessage)
            };
            bot.getApi().sendMessage(chatId, text.substr(0, length));
            text.erase(0, length);
        }
    }

    std::string formatTickets(
        const std::vector<SupportTicket>& tickets,
        bool allTickets
    )
    {
        std::string text{
            allTickets
                ? "Все обращения в поддержку:\n"
                    "Чтобы ответить: /reply <номер> <текст>\n\n"
                : "Твои обращения в поддержку:\n\n"
        };

        for (const SupportTicket& ticket : tickets)
        {
            if (allTickets)
            {
                text += "#" + std::to_string(ticket.id) +
                    " | пользователь " + std::to_string(ticket.userId);
            }
            else
            {
                text += ticket.answered
                    ? "Статус: отвечено | "
                    : "Статус: ожидает ответа | ";
                text += "Дата: ";
            }
            text += ticket.createdAt + "\n";
            text += ticket.message + "\n\n";
        }
        return text;
    }
}


bool isSupportTicketCommand(std::string_view text)
{
    return parseCommand(text).command != SupportCommand::None;
}


void sendSupportTicketList(
    TgBot::Bot& bot,
    SupportTicketRepository& repository,
    int64_t userId,
    int64_t chatId,
    bool allTickets
)
{
    const std::vector<SupportTicket> tickets{
        allTickets
            ? repository.listAll()
            : repository.listForUser(userId)
    };
    if (tickets.empty())
    {
        bot.getApi().sendMessage(
            chatId,
            allTickets
                ? "Неотвеченных обращений в поддержку пока нет."
                : "У тебя пока нет обращений в поддержку."
        );
        return;
    }

    sendText(bot, chatId, formatTickets(tickets, allTickets));
}


void registerSupportTicketHandler(
    TgBot::Bot& bot,
    SupportTicketRepository& repository,
    std::optional<int64_t> adminId
)
{
    bot.getEvents().onAnyMessage(
        [&bot, &repository, adminId](std::shared_ptr<TgBot::Message> message)
        {
            if (!message->from || !message->chat || !message->text)
            {
                return;
            }

            const ParsedCommand command{ parseCommand(*message->text) };
            if (command.command == SupportCommand::None)
            {
                return;
            }

            const int64_t userId{ static_cast<int64_t>(message->from->id) };
            const int64_t chatId{ static_cast<int64_t>(message->chat->id) };
            if (chatId != userId)
            {
                bot.getApi().sendMessage(
                    chatId,
                    "Use support commands in a private chat."
                );
                return;
            }

            if (command.command == SupportCommand::ReplyToTicket)
            {
                if (!adminId || userId != *adminId)
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Эта команда доступна только администратору."
                    );
                    return;
                }

                const auto separator{
                    command.arguments.find_first_of(" \t\r\n")
                };
                if (separator == std::string_view::npos)
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Используй формат: /reply <номер тикета> <ответ>"
                    );
                    return;
                }

                const std::string_view ticketIdText{
                    command.arguments.substr(0, separator)
                };
                int64_t ticketId{};
                const auto [parsedEnd, error]{
                    std::from_chars(
                        ticketIdText.data(),
                        ticketIdText.data() + ticketIdText.size(),
                        ticketId
                    )
                };
                const std::string_view response{
                    trim(command.arguments.substr(separator + 1))
                };
                if (
                    error != std::errc{} ||
                    parsedEnd != ticketIdText.data() + ticketIdText.size() ||
                    ticketId <= 0 ||
                    response.empty()
                )
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Используй формат: /reply <номер тикета> <ответ>"
                    );
                    return;
                }

                const auto ticket{ repository.findById(ticketId) };
                if (!ticket)
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Тикет с таким номером не найден."
                    );
                    return;
                }

                try
                {
                    sendText(
                        bot,
                        ticket->userId,
                        "Ответ на обращение #" +
                            std::to_string(ticket->id) +
                            ":\n\n" + std::string{ response }
                    );
                    repository.markAnswered(ticket->id);
                }
                catch (const TgBot::TgException& exception)
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Не удалось доставить ответ пользователю: " +
                            std::string{ exception.what() }
                    );
                    return;
                }

                bot.getApi().sendMessage(
                    chatId,
                    "Ответ на тикет #" + std::to_string(ticket->id) +
                        " отправлен пользователю."
                );
                return;
            }

            if (command.command == SupportCommand::CreateTicket)
            {
                if (command.arguments.empty())
                {
                    bot.getApi().sendMessage(
                        chatId,
                        "Usage: /help <your support request>"
                    );
                    return;
                }

                repository.create(userId, std::string{ command.arguments });
                bot.getApi().sendMessage(
                    chatId,
                    "Обращение отправлено. Спасибо!"
                );
                return;
            }

            if (!command.arguments.empty())
            {
                bot.getApi().sendMessage(chatId, "Usage: /tickets");
                return;
            }

            const bool allTickets{ adminId && userId == *adminId };
            sendSupportTicketList(
                bot,
                repository,
                userId,
                chatId,
                allTickets
            );
        }
    );
}
