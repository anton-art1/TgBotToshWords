
#include "supportTicketRepository.h"

#include <stdexcept>


namespace
{
    class Statement
    {
    public:
        Statement(sqlite3* db, const char* sql)
            : db_{ db }
        {
            if (sqlite3_prepare_v2(db_, sql, -1, &stmt_, nullptr) != SQLITE_OK)
            {
                throw std::runtime_error{
                    "Failed to prepare SQL statement: " +
                    std::string{ sqlite3_errmsg(db_) }
                };
            }
        }

        ~Statement()
        {
            if (stmt_ != nullptr)
            {
                sqlite3_finalize(stmt_);
            }
        }

        Statement(const Statement&) = delete;
        Statement& operator=(const Statement&) = delete;

        sqlite3_stmt* get() const
        {
            return stmt_;
        }

    private:
        sqlite3* db_;
        sqlite3_stmt* stmt_{};
    };


    std::string columnText(sqlite3_stmt* query, int column, const char* name)
    {
        const auto* value{ sqlite3_column_text(query, column) };
        if (value == nullptr)
        {
            throw std::runtime_error{ std::string{ name } + " is NULL" };
        }
        return reinterpret_cast<const char*>(value);
    }


    std::vector<SupportTicket> readTickets(
        sqlite3* db,
        const char* sql,
        const int64_t* userId
    )
    {
        Statement stmt{ db, sql };
        sqlite3_stmt* query{ stmt.get() };
        if (
            userId != nullptr &&
            sqlite3_bind_int64(query, 1, *userId) != SQLITE_OK
        )
        {
            throw std::runtime_error{ sqlite3_errmsg(db) };
        }

        std::vector<SupportTicket> tickets;
        while (true)
        {
            const int result{ sqlite3_step(query) };
            if (result == SQLITE_DONE)
            {
                return tickets;
            }
            if (result != SQLITE_ROW)
            {
                throw std::runtime_error{ sqlite3_errmsg(db) };
            }

            tickets.push_back({
                .id = sqlite3_column_int64(query, 0),
                .userId = sqlite3_column_int64(query, 1),
                .message = columnText(query, 2, "Ticket message"),
                .createdAt = columnText(query, 3, "Ticket creation date"),
                .answered = sqlite3_column_int(query, 4) != 0
            });
        }
    }
}


SupportTicketRepository::SupportTicketRepository(sqlite3* db)
    : db_{ db }
{
    if (db_ == nullptr)
    {
        throw std::invalid_argument("Database connection is null");
    }
}


int64_t SupportTicketRepository::create(
    int64_t userId,
    const std::string& message
) const
{
    Statement stmt{
        db_,
        "INSERT INTO support_tickets (user_id, message) VALUES (?, ?)"
    };
    sqlite3_stmt* query{ stmt.get() };
    if (
        sqlite3_bind_int64(query, 1, userId) != SQLITE_OK ||
        sqlite3_bind_text(
            query,
            2,
            message.c_str(),
            -1,
            SQLITE_TRANSIENT
        ) != SQLITE_OK
    )
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }
    if (sqlite3_step(query) != SQLITE_DONE)
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }

    return sqlite3_last_insert_rowid(db_);
}


std::optional<SupportTicket> SupportTicketRepository::findById(
    int64_t ticketId
) const
{
    Statement stmt{
        db_,
        "SELECT id, user_id, message, created_at, answered "
        "FROM support_tickets "
        "WHERE id = ?"
    };
    sqlite3_stmt* query{ stmt.get() };
    if (sqlite3_bind_int64(query, 1, ticketId) != SQLITE_OK)
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }

    const int result{ sqlite3_step(query) };
    if (result == SQLITE_DONE)
    {
        return std::nullopt;
    }
    if (result != SQLITE_ROW)
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }

    return SupportTicket{
        .id = sqlite3_column_int64(query, 0),
        .userId = sqlite3_column_int64(query, 1),
        .message = columnText(query, 2, "Ticket message"),
        .createdAt = columnText(query, 3, "Ticket creation date"),
        .answered = sqlite3_column_int(query, 4) != 0
    };
}


void SupportTicketRepository::markAnswered(int64_t ticketId) const
{
    Statement stmt{
        db_,
        "UPDATE support_tickets SET answered = 1 WHERE id = ?"
    };
    sqlite3_stmt* query{ stmt.get() };
    if (sqlite3_bind_int64(query, 1, ticketId) != SQLITE_OK)
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }
    if (sqlite3_step(query) != SQLITE_DONE)
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }
    if (sqlite3_changes(db_) != 1)
    {
        throw std::runtime_error{
            "Ticket was not found while marking answered"
        };
    }
}


std::vector<SupportTicket> SupportTicketRepository::listForUser(
    int64_t userId
) const
{
    return readTickets(
        db_,
        "SELECT id, user_id, message, created_at, answered "
        "FROM support_tickets WHERE user_id = ? ORDER BY id DESC",
        &userId
    );
}


std::vector<SupportTicket> SupportTicketRepository::listAll() const
{
    return readTickets(
        db_,
        "SELECT id, user_id, message, created_at, answered "
        "FROM support_tickets WHERE answered = 0 ORDER BY id DESC",
        nullptr
    );
}
