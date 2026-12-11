
#include "wordRepository.h"

#include <stdexcept>
#include <string>


namespace
{
    class Statement
    {
    public:
        Statement(sqlite3* db, const std::string& sql)
            : stmt_{ nullptr }
        {
            if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt_, nullptr) != SQLITE_OK)
            {
                throw std::runtime_error{
                    "Failed to prepare SQL statement: " +
                    std::string{ sqlite3_errmsg(db) }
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
        sqlite3_stmt* stmt_;
    };


    int levelRank(Level level)
    {
        switch (level)
        {
            case Level::A1:
                return 1;
            case Level::A2:
                return 2;
            case Level::B1:
                return 3;
            case Level::B2:
                return 4;
            case Level::C1:
                return 5;
            case Level::C2:
                return 6;
        }

        throw std::invalid_argument("Unknown English level");
    }


    std::optional<std::string> getRandomUserWord(
        sqlite3* db,
        int64_t userId,
        Level level,
        bool studied
    )
    {
        const std::string studyCondition{
            studied
                ? "EXISTS"
                : "NOT EXISTS"
        };
        Statement stmt{
            db,
            "SELECT words.word FROM words "
            "WHERE CASE words.level "
            "WHEN 'A1' THEN 1 "
            "WHEN 'A2' THEN 2 "
            "WHEN 'B1' THEN 3 "
            "WHEN 'B2' THEN 4 "
            "WHEN 'C1' THEN 5 "
            "WHEN 'C2' THEN 6 "
            "END <= ? "
            "AND " + studyCondition +
            " (SELECT 1 FROM studied_words "
            "WHERE studied_words.word_id = words.id "
            "AND studied_words.user_id = ?) "
            "ORDER BY RANDOM() LIMIT 1"
        };

        sqlite3_stmt* query{ stmt.get() };

        if (
            sqlite3_bind_int(query, 1, levelRank(level)) != SQLITE_OK ||
            sqlite3_bind_int64(query, 2, userId) != SQLITE_OK
        )
        {
            throw std::runtime_error{ sqlite3_errmsg(db) };
        }

        const int result{ sqlite3_step(query) };
        if (result == SQLITE_DONE)
        {
            return std::nullopt;
        }
        if (result != SQLITE_ROW)
        {
            throw std::runtime_error{ sqlite3_errmsg(db) };
        }

        const auto* value{ sqlite3_column_text(query, 0) };
        if (value == nullptr)
        {
            throw std::runtime_error{ "Word is NULL" };
        }

        return std::string{ reinterpret_cast<const char*>(value) };
    }
}


WordRepository::WordRepository(sqlite3* db)
    : db_{ db }
{
    if (db_ == nullptr)
    {
        throw std::invalid_argument("Database connection is null");
    }
}


std::optional<std::string> WordRepository::getRandomWord(Level level) const
{
    Statement stmt{
        db_,
        "SELECT word FROM words "
        "WHERE CASE level "
        "WHEN 'A1' THEN 1 "
        "WHEN 'A2' THEN 2 "
        "WHEN 'B1' THEN 3 "
        "WHEN 'B2' THEN 4 "
        "WHEN 'C1' THEN 5 "
        "WHEN 'C2' THEN 6 "
        "END <= ? "
        "ORDER BY RANDOM() LIMIT 1"
    };

    sqlite3_stmt* query{ stmt.get() };

    if (sqlite3_bind_int(query, 1, levelRank(level)) != SQLITE_OK)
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

    const auto* value{ sqlite3_column_text(query, 0) };
    if (value == nullptr)
    {
        throw std::runtime_error{ "Word is NULL" };
    }

    return std::string{ reinterpret_cast<const char*>(value) };
}


std::optional<std::string> WordRepository::getRandomUnstudiedWord(
    int64_t userId,
    Level level
) const
{
    return getRandomUserWord(db_, userId, level, false);
}


std::optional<std::string> WordRepository::getRandomStudiedWord(
    int64_t userId,
    Level level
) const
{
    return getRandomUserWord(db_, userId, level, true);
}


void WordRepository::markWordAsStudied(
    int64_t userId,
    const std::string& word
) const
{
    Statement stmt{
        db_,
        "INSERT INTO studied_words (user_id, word_id) "
        "SELECT ?, id FROM words WHERE word = ? "
        "ON CONFLICT (user_id, word_id) DO NOTHING"
    };

    sqlite3_stmt* query{ stmt.get() };
    if (
        sqlite3_bind_int64(query, 1, userId) != SQLITE_OK ||
        sqlite3_bind_text(
            query,
            2,
            word.c_str(),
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
}
