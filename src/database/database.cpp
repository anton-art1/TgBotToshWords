
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "database.h"

namespace
{
    std::vector<std::string> parseCsvRow(std::string_view row)
    {
        std::vector<std::string> fields;
        std::string field;
        bool quoted{};
        for (std::size_t index{}; index < row.size(); ++index)
        {
            const char character{ row[index] };
            if (quoted)
            {
                if (
                    character == '"' &&
                    index + 1 < row.size() &&
                    row[index + 1] == '"'
                )
                {
                    field += '"';
                    ++index;
                }
                else if (character == '"')
                {
                    quoted = false;
                }
                else
                {
                    field += character;
                }
            }
            else if (character == '"')
            {
                if (!field.empty())
                {
                    throw std::runtime_error{
                        "Unexpected quote in irregular verbs CSV"
                    };
                }
                quoted = true;
            }
            else if (character == ',')
            {
                fields.push_back(std::move(field));
                field.clear();
            }
            else
            {
                field += character;
            }
        }

        if (quoted)
        {
            throw std::runtime_error{
                "Unterminated quoted field in irregular verbs CSV"
            };
        }
        fields.push_back(std::move(field));
        return fields;
    }

    std::filesystem::path irregularVerbsCsvPath()
    {
        std::filesystem::path directory{ std::filesystem::current_path() };
        while (true)
        {
            const auto candidate{
                directory / "assets" / "irregular_verbs.csv"
            };
            if (std::filesystem::is_regular_file(candidate))
            {
                return candidate;
            }

            const auto parent{ directory.parent_path() };
            if (parent == directory)
            {
                break;
            }
            directory = parent;
        }

        throw std::runtime_error{
            "Could not find assets/irregular_verbs.csv from the working directory"
        };
    }

    bool hasColumn(
        sqlite3* db,
        const char* table,
        std::string_view columnName
    )
    {
        const std::string query{
            "PRAGMA table_info(" + std::string{ table } + ")"
        };
        sqlite3_stmt* statement{};
        if (
            sqlite3_prepare_v2(
                db,
                query.c_str(),
                -1,
                &statement,
                nullptr
            ) != SQLITE_OK
        )
        {
            throw std::runtime_error{ sqlite3_errmsg(db) };
        }

        bool found{};
        int result{};
        while ((result = sqlite3_step(statement)) == SQLITE_ROW)
        {
            const auto* name{ sqlite3_column_text(statement, 1) };
            if (
                name != nullptr &&
                std::string_view{
                    reinterpret_cast<const char*>(name)
                } == columnName
            )
            {
                found = true;
            }
        }

        if (result != SQLITE_DONE)
        {
            const std::string error{ sqlite3_errmsg(db) };
            sqlite3_finalize(statement);
            throw std::runtime_error{ error };
        }
        if (sqlite3_finalize(statement) != SQLITE_OK)
        {
            throw std::runtime_error{ sqlite3_errmsg(db) };
        }
        return found;
    }

    void loadIrregularVerbs(sqlite3* db)
    {
        const auto csvPath{ irregularVerbsCsvPath() };
        std::ifstream csv{ csvPath };
        if (!csv)
        {
            throw std::runtime_error{
                "Failed to open irregular verbs CSV: " + csvPath.string()
            };
        }

        std::string line;
        const std::vector<std::string> expectedHeader{
            "sort_order",
            "base_form",
            "past_simple",
            "past_participle",
            "translation"
        };
        if (!std::getline(csv, line) || parseCsvRow(line) != expectedHeader)
        {
            throw std::runtime_error{
                "Invalid header in irregular verbs CSV: " + csvPath.string()
            };
        }

        char* errorMessage{};
        if (
            sqlite3_exec(db, "BEGIN TRANSACTION;", nullptr, nullptr, &errorMessage) !=
            SQLITE_OK
        )
        {
            const std::string error{
                errorMessage ? errorMessage : sqlite3_errmsg(db)
            };
            sqlite3_free(errorMessage);
            throw std::runtime_error{ error };
        }

        sqlite3_stmt* insert{};
        const char* sql{
            "INSERT INTO irregular_verbs ("
            "sort_order, base_form, past_simple, past_participle, translation"
            ") VALUES (?, ?, ?, ?, ?) "
            "ON CONFLICT(base_form) DO UPDATE SET "
            "sort_order = excluded.sort_order, "
            "past_simple = excluded.past_simple, "
            "past_participle = excluded.past_participle, "
            "translation = excluded.translation"
        };
        if (sqlite3_prepare_v2(db, sql, -1, &insert, nullptr) != SQLITE_OK)
        {
            const std::string error{ sqlite3_errmsg(db) };
            sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
            throw std::runtime_error{ error };
        }

        try
        {
            std::size_t lineNumber{ 1 };
            while (std::getline(csv, line))
            {
                ++lineNumber;
                const std::vector<std::string> fields{ parseCsvRow(line) };
                if (
                    fields.size() != 5 ||
                    fields[0].empty() ||
                    fields[1].empty() ||
                    fields[2].empty() ||
                    fields[3].empty() ||
                    fields[4].empty()
                )
                {
                    throw std::runtime_error{
                        "Invalid irregular verbs CSV row at line " +
                        std::to_string(lineNumber)
                    };
                }

                std::size_t sortOrder{};
                try
                {
                    std::size_t parsed{};
                    sortOrder = std::stoull(fields[0], &parsed);
                    if (parsed != fields[0].size() || sortOrder == 0)
                    {
                        throw std::runtime_error{ "Invalid sort order" };
                    }
                }
                catch (const std::exception&)
                {
                    throw std::runtime_error{
                        "Invalid sort order at irregular verbs CSV line " +
                        std::to_string(lineNumber)
                    };
                }

                if (
                    sqlite3_bind_int64(
                        insert,
                        1,
                        static_cast<sqlite3_int64>(sortOrder)
                    ) != SQLITE_OK
                )
                {
                    throw std::runtime_error{ sqlite3_errmsg(db) };
                }
                for (int index{}; index < 4; ++index)
                {
                    if (
                        sqlite3_bind_text(
                            insert,
                            index + 2,
                            fields[static_cast<std::size_t>(index) + 1].c_str(),
                            -1,
                            SQLITE_TRANSIENT
                        ) != SQLITE_OK
                    )
                    {
                        throw std::runtime_error{ sqlite3_errmsg(db) };
                    }
                }
                if (sqlite3_step(insert) != SQLITE_DONE)
                {
                    throw std::runtime_error{ sqlite3_errmsg(db) };
                }
                if (
                    sqlite3_reset(insert) != SQLITE_OK ||
                    sqlite3_clear_bindings(insert) != SQLITE_OK
                )
                {
                    throw std::runtime_error{ sqlite3_errmsg(db) };
                }
            }

            if (!csv.eof())
            {
                throw std::runtime_error{
                    "Failed to read irregular verbs CSV: " + csvPath.string()
                };
            }
            if (sqlite3_finalize(insert) != SQLITE_OK)
            {
                insert = nullptr;
                throw std::runtime_error{ sqlite3_errmsg(db) };
            }
            insert = nullptr;

            if (
                sqlite3_exec(db, "COMMIT;", nullptr, nullptr, &errorMessage) !=
                SQLITE_OK
            )
            {
                const std::string error{
                    errorMessage ? errorMessage : sqlite3_errmsg(db)
                };
                sqlite3_free(errorMessage);
                throw std::runtime_error{ error };
            }
        }
        catch (...)
        {
            if (insert != nullptr)
            {
                sqlite3_finalize(insert);
            }
            sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
            throw;
        }
    }
}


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

        CREATE TABLE IF NOT EXISTS recently_shown_words (
            user_id INTEGER PRIMARY KEY
                REFERENCES users(telegram_id) ON DELETE CASCADE,
            text TEXT NOT NULL
                CHECK (text NOT GLOB '*[^01]*'),
            filter_date TEXT NOT NULL DEFAULT ''
        );

        CREATE TABLE IF NOT EXISTS support_tickets (
            id INTEGER PRIMARY KEY,
            user_id INTEGER NOT NULL,
            message TEXT NOT NULL
                CHECK (length(trim(message)) > 0),
            created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
            answered INTEGER NOT NULL DEFAULT 0
                CHECK (answered IN (0, 1))
        );

        CREATE INDEX IF NOT EXISTS support_tickets_user_id_id
            ON support_tickets(user_id, id DESC);

        CREATE TABLE IF NOT EXISTS irregular_verbs (
            id INTEGER PRIMARY KEY,
            sort_order INTEGER NOT NULL UNIQUE,
            base_form TEXT NOT NULL UNIQUE,
            past_simple TEXT NOT NULL,
            past_participle TEXT NOT NULL,
            translation TEXT NOT NULL
        );

        CREATE TABLE IF NOT EXISTS user_irregular_verbs (
            user_id INTEGER NOT NULL
                REFERENCES users(telegram_id) ON DELETE CASCADE,
            verb_id INTEGER NOT NULL
                REFERENCES irregular_verbs(id) ON DELETE CASCADE,
            first_seen_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
            PRIMARY KEY (user_id, verb_id)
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

        CREATE TABLE IF NOT EXISTS studied_user_words (
            user_id INTEGER NOT NULL
                REFERENCES users(telegram_id) ON DELETE CASCADE,
            user_word_id INTEGER NOT NULL
                REFERENCES user_words(id) ON DELETE CASCADE,
            studied_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
            PRIMARY KEY (user_id, user_word_id)
        );

    )");

    loadIrregularVerbs(db_);

    if (!hasColumn(db_, "recently_shown_words", "filter_date"))
    {
        execute(
            "ALTER TABLE recently_shown_words "
            "ADD COLUMN filter_date TEXT NOT NULL DEFAULT '';"
        );
    }

    if (!hasColumn(db_, "support_tickets", "answered"))
    {
        execute(
            "ALTER TABLE support_tickets "
            "ADD COLUMN answered INTEGER NOT NULL DEFAULT 0 "
            "CHECK (answered IN (0, 1));"
        );
    }
}
