
#include "wordRepository.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <string_view>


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

    std::string columnText(sqlite3_stmt* query, int column, const char* name)
    {
        const auto* value{ sqlite3_column_text(query, column) };
        if (value == nullptr)
        {
            throw std::runtime_error{ std::string{ name } + " is NULL" };
        }

        return reinterpret_cast<const char*>(value);
    }

    void appendTranslations(Word& word, std::string_view value)
    {
        while (true)
        {
            const auto separator{ value.find(';') };
            const auto part{ value.substr(0, separator) };
            const auto first{ part.find_first_not_of(" \t\n\r") };
            if (first != std::string_view::npos)
            {
                const auto last{ part.find_last_not_of(" \t\n\r") };
                word.translations.emplace_back(
                    part.substr(first, last - first + 1)
                );
            }

            if (separator == std::string_view::npos)
            {
                break;
            }
            value.remove_prefix(separator + 1);
        }
    }


    Word readWord(sqlite3* db, sqlite3_stmt* query)
    {
        Word word;
        const int64_t wordId{ sqlite3_column_int64(query, 0) };
        word.word = columnText(query, 1, "Word");
        word.transcription = columnText(query, 2, "Transcription");

        const auto level{ parseLevel("level_" + columnText(query, 3, "Level")) };
        if (!level)
        {
            throw std::runtime_error{ level.error() };
        }
        word.level = *level;

        Statement translations{
            db,
            "SELECT translation FROM word_translations "
            "WHERE word_id = ? ORDER BY translation"
        };
        sqlite3_stmt* translationQuery{ translations.get() };
        if (sqlite3_bind_int64(translationQuery, 1, wordId) != SQLITE_OK)
        {
            throw std::runtime_error{ sqlite3_errmsg(db) };
        }

        while (true)
        {
            const int result{ sqlite3_step(translationQuery) };
            if (result == SQLITE_DONE)
            {
                break;
            }
            if (result != SQLITE_ROW)
            {
                throw std::runtime_error{ sqlite3_errmsg(db) };
            }

            appendTranslations(
                word,
                columnText(translationQuery, 0, "Translation")
            );
        }

        std::sort(word.translations.begin(), word.translations.end());
        return word;
    }


    std::optional<Word> getRandomUserWord(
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
            "SELECT words.id, words.word, words.transcription, words.level "
            "FROM words "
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

        return readWord(db, query);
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


std::optional<Word> WordRepository::getRandomWord(Level level) const
{
    Statement stmt{
        db_,
        "SELECT id, word, transcription, level FROM words "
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

    return readWord(db_, query);
}


std::optional<Word> WordRepository::getRandomUnstudiedWord(
    int64_t userId,
    Level level
) const
{
    return getRandomUserWord(db_, userId, level, false);
}


std::optional<Word> WordRepository::getRandomStudiedWord(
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
