#include "irregularVerbRepository.h"

#include <stdexcept>
#include <string>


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
}


IrregularVerbRepository::IrregularVerbRepository(sqlite3* db)
    : db_{ db }
{
    if (db_ == nullptr)
    {
        throw std::invalid_argument("Database connection is null");
    }
}


std::vector<IrregularVerb> IrregularVerbRepository::listAll() const
{
    Statement stmt{
        db_,
        "SELECT id, base_form, past_simple, past_participle, translation "
        "FROM irregular_verbs ORDER BY sort_order"
    };
    sqlite3_stmt* query{ stmt.get() };

    std::vector<IrregularVerb> verbs;
    while (true)
    {
        const int result{ sqlite3_step(query) };
        if (result == SQLITE_DONE)
        {
            return verbs;
        }
        if (result != SQLITE_ROW)
        {
            throw std::runtime_error{ sqlite3_errmsg(db_) };
        }

        verbs.push_back({
            .id = sqlite3_column_int64(query, 0),
            .baseForm = columnText(query, 1, "Verb base form"),
            .pastSimple = columnText(query, 2, "Verb past simple"),
            .pastParticiple = columnText(query, 3, "Verb past participle"),
            .translation = columnText(query, 4, "Verb translation")
        });
    }
}


bool IrregularVerbRepository::hasSeen(int64_t userId, int64_t verbId) const
{
    Statement stmt{
        db_,
        "SELECT 1 FROM user_irregular_verbs "
        "WHERE user_id = ? AND verb_id = ?"
    };
    sqlite3_stmt* query{ stmt.get() };
    if (
        sqlite3_bind_int64(query, 1, userId) != SQLITE_OK ||
        sqlite3_bind_int64(query, 2, verbId) != SQLITE_OK
    )
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }

    const int result{ sqlite3_step(query) };
    if (result == SQLITE_ROW)
    {
        return true;
    }
    if (result == SQLITE_DONE)
    {
        return false;
    }
    throw std::runtime_error{ sqlite3_errmsg(db_) };
}


bool IrregularVerbRepository::markSeen(int64_t userId, int64_t verbId) const
{
    Statement stmt{
        db_,
        "INSERT OR IGNORE INTO user_irregular_verbs (user_id, verb_id) "
        "VALUES (?, ?)"
    };
    sqlite3_stmt* query{ stmt.get() };
    if (
        sqlite3_bind_int64(query, 1, userId) != SQLITE_OK ||
        sqlite3_bind_int64(query, 2, verbId) != SQLITE_OK
    )
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }
    if (sqlite3_step(query) != SQLITE_DONE)
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }

    return sqlite3_changes(db_) == 1;
}
