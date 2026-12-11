
#include <stdexcept>

#include "database.h"


Database::Database(const char* filename)
{
    if (sqlite3_open(filename, &db_) != SQLITE_OK)
    {
        const std::string error{ db_ ? sqlite3_errmsg(db_) : "Unknown error" };
        if (db_)
        {
            sqlite3_close_v2(db_);
        }
        db_ = nullptr;
        throw std::runtime_error{ "Failed to open database: " + error };
    }

    try
    {
        execute("PRAGMA foreign_keys = ON;");
        initialize();
    }
    catch (...)
    {
        sqlite3_close_v2(db_);
        db_ = nullptr;
        throw;
    }
}


Database::~Database()
{
    if (db_)
    {
        sqlite3_close_v2(db_);
    }
}


sqlite3* Database::handle() const noexcept
{
    return db_;
}


void Database::execute(const char* sql)
{
    char* errorMessage{};

    const int result{ sqlite3_exec(db_, sql, nullptr, nullptr, &errorMessage) };

    if (result != SQLITE_OK)
    {
        std::string error{
            errorMessage ? errorMessage : sqlite3_errmsg(db_)
        };
        sqlite3_free(errorMessage);
        throw std::runtime_error{ "Failed to execute SQL: " + error };
    }
}


void Database::initialize()
{
    execute(R"(
        CREATE TABLE IF NOT EXISTS users (
            telegram_id INTEGER PRIMARY KEY,
            level TEXT NOT NULL
                CHECK (level IN ('A1', 'A2', 'B1', 'B2', 'C1', 'C2'))
        );

        CREATE TABLE IF NOT EXISTS user_states (
            telegram_id INTEGER PRIMARY KEY,
            state TEXT NOT NULL
                CHECK (state IN (
                    'ChoosingLevelMethod',
                    'ChoosingLevel',
                    'TakingLevelTest',
                    'MainMenu'
                ))
        );

        CREATE TABLE IF NOT EXISTS words (
            id INTEGER PRIMARY KEY,
            word TEXT NOT NULL COLLATE NOCASE UNIQUE,
            transcription TEXT NOT NULL,
            level TEXT NOT NULL
                CHECK (level IN ('A1', 'A2', 'B1', 'B2', 'C1', 'C2'))
        );

        CREATE TABLE IF NOT EXISTS word_translations (
            word_id INTEGER NOT NULL
                REFERENCES words(id) ON DELETE CASCADE,
            translation TEXT NOT NULL,
            PRIMARY KEY (word_id, translation)
        );

        CREATE TABLE IF NOT EXISTS studied_words (
            user_id INTEGER NOT NULL
                REFERENCES users(telegram_id) ON DELETE CASCADE,
            word_id INTEGER NOT NULL
                REFERENCES words(id) ON DELETE CASCADE,
            studied_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
            PRIMARY KEY (user_id, word_id)
        );

        CREATE TABLE IF NOT EXISTS user_words (
            id INTEGER PRIMARY KEY,
            user_id INTEGER NOT NULL
                REFERENCES users(telegram_id) ON DELETE CASCADE,
            word TEXT NOT NULL COLLATE NOCASE,
            transcription TEXT NOT NULL,
            level TEXT NOT NULL
                CHECK (level IN ('A1', 'A2', 'B1', 'B2', 'C1', 'C2')),
            UNIQUE (user_id, word)
        );

        CREATE TABLE IF NOT EXISTS user_word_translations (
            user_word_id INTEGER NOT NULL
                REFERENCES user_words(id) ON DELETE CASCADE,
            translation TEXT NOT NULL,
            PRIMARY KEY (user_word_id, translation)
        );
    )");
}
