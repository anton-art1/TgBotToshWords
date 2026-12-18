
#include <stdexcept>

#include "userRepository.h"


namespace
{
    std::string userStateToString(UserState state)
    {
        switch (state)
        {
            case UserState::ChoosingLevelMethod:
                return "ChoosingLevelMethod";
            case UserState::ChoosingLevel:
                return "ChoosingLevel";
            case UserState::TakingLevelTest:
                return "TakingLevelTest";
            case UserState::MainMenu:
                return "MainMenu";
        }

        throw std::invalid_argument("Unknown user state");
    }

    UserState userStateFromString(const std::string& state)
    {
        if (state == "ChoosingLevelMethod")
        {
            return UserState::ChoosingLevelMethod;
        }
        if (state == "ChoosingLevel")
        {
            return UserState::ChoosingLevel;
        }
        if (state == "TakingLevelTest")
        {
            return UserState::TakingLevelTest;
        }
        if (state == "MainMenu")
        {
            return UserState::MainMenu;
        }

        throw std::runtime_error("Unknown user state in database");
    }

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
}


UserRepository::UserRepository(sqlite3* db)
    : db_{ db }
{
    if (db_ == nullptr)
    {
        throw std::invalid_argument("Database connection is null");
    }
}


void UserRepository::saveLevel(int64_t userId, Level level)
{
    Statement stmt{
        db_,
        "INSERT INTO users (telegram_id, level)"
        "VALUES (?, ?)"
        "ON CONFLICT(telegram_id)"
        "DO UPDATE SET level = excluded.level;"
    };

    sqlite3_stmt* query{ stmt.get() };


    std::string levelStr{ levelToString(level) };
    if (sqlite3_bind_int64(query, 1, userId) != SQLITE_OK ||
        sqlite3_bind_text(query, 2, levelStr.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK)
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }

    if (sqlite3_step(query) != SQLITE_DONE)
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }
}


std::optional<Level> UserRepository::findLevel(int64_t userId) const
{
    Statement stmt {
        db_,
        "SELECT level FROM users WHERE telegram_id = ?"
    };
    
    sqlite3_stmt* query{ stmt.get() };

    if (sqlite3_bind_int64(query, 1, userId) != SQLITE_OK)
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
        throw std::runtime_error{ "User level is NULL" };
    }

    const std::string levelStr{ reinterpret_cast<const char*>(value) };

    const auto parsedLevel{ parseLevel("level_" + levelStr) };
    if (!parsedLevel)
    {
        throw std::runtime_error{ "Failed to parse user level" };
    }

    return parsedLevel.value();
}


void UserRepository::saveState(int64_t userId, UserState state)
{
    Statement stmt{
        db_,
        "INSERT INTO user_states (telegram_id, state)"
        "VALUES (?, ?)"
        "ON CONFLICT(telegram_id)"
        "DO UPDATE SET state = excluded.state;"
    };

    sqlite3_stmt* query{ stmt.get() };
    const std::string stateStr{ userStateToString(state) };

    if (sqlite3_bind_int64(query, 1, userId) != SQLITE_OK ||
        sqlite3_bind_text(
            query,
            2,
            stateStr.c_str(),
            -1,
            SQLITE_TRANSIENT
        ) != SQLITE_OK)
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }

    if (sqlite3_step(query) != SQLITE_DONE)
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }
}


std::optional<UserState> UserRepository::findState(int64_t userId) const
{
    Statement stmt{
        db_,
        "SELECT state FROM user_states WHERE telegram_id = ?"
    };

    sqlite3_stmt* query{ stmt.get() };
    if (sqlite3_bind_int64(query, 1, userId) != SQLITE_OK)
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
        throw std::runtime_error{ "User state is NULL" };
    }

    return userStateFromString(
        reinterpret_cast<const char*>(value)
    );
}
