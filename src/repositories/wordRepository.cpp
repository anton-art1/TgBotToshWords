
#include "wordRepository.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <random>
#include <cmath>
#include <utility>


namespace
{
    constexpr std::size_t defaultBloomFilterSize{ 1024 };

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
        word.isUserWord = sqlite3_column_int(query, 4) != 0;

        const auto level{ parseLevel("level_" + columnText(query, 3, "Level")) };
        if (!level)
        {
            throw std::runtime_error{ level.error() };
        }
        word.level = *level;

        Statement translations{
            db,
            word.isUserWord
                ? "SELECT translation FROM user_word_translations "
                  "WHERE user_word_id = ? ORDER BY translation"
                : "SELECT translation FROM word_translations "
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


    std::string userWordsSql(bool studied, bool random)
    {
        const std::string studyCondition{
            studied
                ? "EXISTS"
                : "NOT EXISTS"
        };
        return
            "SELECT id, word, transcription, level, is_user_word "
            "FROM ("
            "SELECT words.id, words.word, words.transcription, words.level, "
            "0 AS is_user_word "
            "FROM words "
            "WHERE CASE words.level "
            "WHEN 'A1' THEN 1 WHEN 'A2' THEN 2 WHEN 'B1' THEN 3 "
            "WHEN 'B2' THEN 4 WHEN 'C1' THEN 5 WHEN 'C2' THEN 6 END = ? "
            "AND " + studyCondition +
            " (SELECT 1 FROM studied_words "
            "WHERE studied_words.word_id = words.id "
            "AND studied_words.user_id = ?) "
            "UNION ALL "
            "SELECT user_words.id, user_words.word, user_words.transcription, "
            "user_words.level, 1 AS is_user_word "
            "FROM user_words "
            "WHERE user_words.user_id = ? "
            "AND CASE user_words.level "
            "WHEN 'A1' THEN 1 WHEN 'A2' THEN 2 WHEN 'B1' THEN 3 "
            "WHEN 'B2' THEN 4 WHEN 'C1' THEN 5 WHEN 'C2' THEN 6 END = ? "
            "AND " + studyCondition +
            " (SELECT 1 FROM studied_user_words "
            "WHERE studied_user_words.user_word_id = user_words.id "
            "AND studied_user_words.user_id = ?)"
            ")" +
            (random ? " ORDER BY RANDOM() LIMIT 1" : "");
    }


    std::vector<Word> getUserWords(
        sqlite3* db,
        int64_t userId,
        Level level,
        bool studied
    )
    {
        Statement stmt{ db, userWordsSql(studied, false) };
        sqlite3_stmt* query{ stmt.get() };

        if (
            sqlite3_bind_int(query, 1, levelRank(level)) != SQLITE_OK ||
            sqlite3_bind_int64(query, 2, userId) != SQLITE_OK ||
            sqlite3_bind_int64(query, 3, userId) != SQLITE_OK ||
            sqlite3_bind_int(query, 4, levelRank(level)) != SQLITE_OK ||
            sqlite3_bind_int64(query, 5, userId) != SQLITE_OK
        )
        {
            throw std::runtime_error{ sqlite3_errmsg(db) };
        }

        std::vector<Word> words;
        while (true)
        {
            const int result{ sqlite3_step(query) };
            if (result == SQLITE_DONE)
            {
                return words;
            }
            if (result != SQLITE_ROW)
            {
                throw std::runtime_error{ sqlite3_errmsg(db) };
            }

            words.push_back(readWord(db, query));
        }
    }

    std::optional<Word> getRandomUserWord(
        sqlite3* db,
        int64_t userId,
        Level level,
        bool studied
    )
    {
        Statement stmt{ db, userWordsSql(studied, true) };
        sqlite3_stmt* query{ stmt.get() };
        if (
            sqlite3_bind_int(query, 1, levelRank(level)) != SQLITE_OK ||
            sqlite3_bind_int64(query, 2, userId) != SQLITE_OK ||
            sqlite3_bind_int64(query, 3, userId) != SQLITE_OK ||
            sqlite3_bind_int(query, 4, levelRank(level)) != SQLITE_OK ||
            sqlite3_bind_int64(query, 5, userId) != SQLITE_OK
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


    std::uint64_t fnv1a(std::string_view value, std::uint64_t seed)
    {
        constexpr std::uint64_t prime{ 1099511628211ULL };
        std::uint64_t hash{ seed };
        for (const unsigned char character : value)
        {
            hash ^= character;
            hash *= prime;
        }
        return hash;
    }


    std::array<std::size_t, 3> bloomFilterIndexes(
        std::string_view word,
        std::size_t filterSize
    )
    {
        constexpr std::uint64_t offsetBasis{ 14695981039346656037ULL };
        constexpr std::uint64_t secondSeed{ 0x84222325cbf29ce4ULL };
        const std::uint64_t firstHash{ fnv1a(word, offsetBasis) };
        const std::uint64_t secondHash{ fnv1a(word, secondSeed) | 1ULL };

        return {
            static_cast<std::size_t>(firstHash % filterSize),
            static_cast<std::size_t>((firstHash + secondHash) % filterSize),
            static_cast<std::size_t>(
                (firstHash + 2 * secondHash) % filterSize
            )
        };
    }


    bool bloomFilterContains(std::string_view filter, std::string_view word)
    {
        if (filter.empty())
        {
            return false;
        }

        const auto indexes{ bloomFilterIndexes(word, filter.size()) };
        return std::all_of(
            indexes.begin(),
            indexes.end(),
            [filter](std::size_t index) { return filter[index] == '1'; }
        );
    }


    void addToBloomFilter(std::string& filter, std::string_view word)
    {
        const auto indexes{ bloomFilterIndexes(word, filter.size()) };
        for (const std::size_t index : indexes)
        {
            filter[index] = '1';
        }
    }


    std::string currentUtcDate(sqlite3* db)
    {
        Statement stmt{ db, "SELECT date('now')" };
        sqlite3_stmt* query{ stmt.get() };
        if (sqlite3_step(query) != SQLITE_ROW)
        {
            throw std::runtime_error{ sqlite3_errmsg(db) };
        }
        return columnText(query, 0, "Current date");
    }


    void saveBloomFilter(
        sqlite3* db,
        int64_t userId,
        const std::string& filter,
        const std::string& date
    )
    {
        Statement stmt{
            db,
            "INSERT INTO recently_shown_words (user_id, text, filter_date) "
            "VALUES (?, ?, ?) "
            "ON CONFLICT (user_id) DO UPDATE SET "
            "text = excluded.text, filter_date = excluded.filter_date"
        };
        sqlite3_stmt* query{ stmt.get() };
        if (
            sqlite3_bind_int64(query, 1, userId) != SQLITE_OK ||
            sqlite3_bind_text(
                query,
                2,
                filter.c_str(),
                -1,
                SQLITE_TRANSIENT
            ) != SQLITE_OK ||
            sqlite3_bind_text(
                query,
                3,
                date.c_str(),
                -1,
                SQLITE_TRANSIENT
            ) != SQLITE_OK
        )
        {
            throw std::runtime_error{ sqlite3_errmsg(db) };
        }
        if (sqlite3_step(query) != SQLITE_DONE)
        {
            throw std::runtime_error{ sqlite3_errmsg(db) };
        }
    }


    std::string loadBloomFilter(
        sqlite3* db,
        int64_t userId,
        std::string& filterDate
    )
    {
        filterDate = currentUtcDate(db);
        Statement stmt{
            db,
            "SELECT text, filter_date FROM recently_shown_words "
            "WHERE user_id = ?"
        };
        sqlite3_stmt* query{ stmt.get() };
        if (sqlite3_bind_int64(query, 1, userId) != SQLITE_OK)
        {
            throw std::runtime_error{ sqlite3_errmsg(db) };
        }

        const int result{ sqlite3_step(query) };
        if (result == SQLITE_DONE)
        {
            return std::string(defaultBloomFilterSize, '0');
        }
        if (result != SQLITE_ROW)
        {
            throw std::runtime_error{ sqlite3_errmsg(db) };
        }

        std::string filter{ columnText(query, 0, "Bloom filter") };
        if (filter.empty())
        {
            filter.assign(defaultBloomFilterSize, '0');
        }
        const std::string storedDate{ columnText(query, 1, "Bloom filter date") };
        if (storedDate != filterDate)
        {
            filter.assign(filter.size(), '0');
            saveBloomFilter(db, userId, filter, filterDate);
        }
        return filter;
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
        "SELECT id, word, transcription, level, 0 FROM words "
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
    struct RankedCandidates
    {
        int rank;
        std::vector<Word> notRecentlyShown;
        std::vector<Word> recentlyShown;
    };

    const int targetRank{ levelRank(level) };
    const float sigma{ 1.2f };
    std::string filterDate;
    std::string bloomFilter{ loadBloomFilter(db_, userId, filterDate) };

    std::vector<RankedCandidates> candidatesByRank;
    bool hasNotRecentlyShown{};

    for (int rank{ targetRank }; rank >= 1; --rank)
    {
        std::vector<Word> words{
            getUserWords(
                db_,
                userId,
                static_cast<Level>(rank - 1),
                true
            )
        };
        if (words.empty())
        {
            continue;
        }

        RankedCandidates ranked{ .rank = rank };
        for (Word& word : words)
        {
            if (bloomFilterContains(bloomFilter, word.word))
            {
                ranked.recentlyShown.push_back(std::move(word));
            }
            else
            {
                ranked.notRecentlyShown.push_back(std::move(word));
                hasNotRecentlyShown = true;
            }
        }

        candidatesByRank.push_back(std::move(ranked));
    }

    std::vector<Word> candidates;
    std::vector<float> weights;
    std::random_device rd;
    std::mt19937 gen{ rd() };
    for (RankedCandidates& ranked : candidatesByRank)
    {
        std::vector<Word>& choices{
            hasNotRecentlyShown
                ? ranked.notRecentlyShown
                : ranked.recentlyShown
        };
        if (choices.empty())
        {
            continue;
        }

        std::uniform_int_distribution<std::size_t> wordDist{
            0,
            choices.size() - 1
        };
        candidates.push_back(std::move(choices[wordDist(gen)]));

        const float distance{
            static_cast<float>(targetRank - ranked.rank)
        };
        const float weight{ std::expf(
            -(distance * distance) / (2.f * sigma * sigma)
        ) };

        weights.push_back(weight);
    }

    if (candidates.empty())
    {
        return std::nullopt;
    }

    std::discrete_distribution<size_t> dist{ 
        weights.begin(),
        weights.end()
    };

    Word& selected{ candidates[dist(gen)] };
    addToBloomFilter(bloomFilter, selected.word);
    saveBloomFilter(db_, userId, bloomFilter, filterDate);
    return selected;
}


void WordRepository::markWordAsStudied(
    int64_t userId,
    const Word& word
) const
{
    const std::string queryText{
        word.isUserWord
            ? "INSERT INTO studied_user_words (user_id, user_word_id) "
              "SELECT ?, id FROM user_words WHERE user_id = ? AND word = ? "
              "ON CONFLICT (user_id, user_word_id) DO NOTHING"
            : "INSERT INTO studied_words (user_id, word_id) "
              "SELECT ?, id FROM words WHERE word = ? "
              "ON CONFLICT (user_id, word_id) DO NOTHING"
    };
    Statement stmt{
        db_,
        queryText
    };

    sqlite3_stmt* query{ stmt.get() };
    if (word.isUserWord)
    {
        if (
            sqlite3_bind_int64(query, 1, userId) != SQLITE_OK ||
            sqlite3_bind_int64(query, 2, userId) != SQLITE_OK ||
            sqlite3_bind_text(
                query,
                3,
                word.word.c_str(),
                -1,
                SQLITE_TRANSIENT
            ) != SQLITE_OK
        )
        {
            throw std::runtime_error{ sqlite3_errmsg(db_) };
        }
    }
    else if (
        sqlite3_bind_int64(query, 1, userId) != SQLITE_OK ||
        sqlite3_bind_text(
            query,
            2,
            word.word.c_str(),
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


void WordRepository::markWordsBelowLevelAsStudied(
    int64_t userId,
    Level level
) const
{
    Statement builtinWords{
        db_,
        "INSERT INTO studied_words (user_id, word_id) "
        "SELECT ?, id FROM words "
        "WHERE CASE level "
        "WHEN 'A1' THEN 1 WHEN 'A2' THEN 2 WHEN 'B1' THEN 3 "
        "WHEN 'B2' THEN 4 WHEN 'C1' THEN 5 WHEN 'C2' THEN 6 END < ? "
        "ON CONFLICT (user_id, word_id) DO NOTHING"
    };
    sqlite3_stmt* builtinQuery{ builtinWords.get() };
    if (
        sqlite3_bind_int64(builtinQuery, 1, userId) != SQLITE_OK ||
        sqlite3_bind_int(builtinQuery, 2, levelRank(level)) != SQLITE_OK
    )
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }
    if (sqlite3_step(builtinQuery) != SQLITE_DONE)
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }

    Statement userWords{
        db_,
        "INSERT INTO studied_user_words (user_id, user_word_id) "
        "SELECT ?, id FROM user_words WHERE user_id = ? "
        "AND CASE level "
        "WHEN 'A1' THEN 1 WHEN 'A2' THEN 2 WHEN 'B1' THEN 3 "
        "WHEN 'B2' THEN 4 WHEN 'C1' THEN 5 WHEN 'C2' THEN 6 END < ? "
        "ON CONFLICT (user_id, user_word_id) DO NOTHING"
    };
    sqlite3_stmt* userQuery{ userWords.get() };
    if (
        sqlite3_bind_int64(userQuery, 1, userId) != SQLITE_OK ||
        sqlite3_bind_int64(userQuery, 2, userId) != SQLITE_OK ||
        sqlite3_bind_int(userQuery, 3, levelRank(level)) != SQLITE_OK
    )
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }
    if (sqlite3_step(userQuery) != SQLITE_DONE)
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }
}


int64_t WordRepository::getStudiedWordCount(
    int64_t userId,
    Level level
) const
{
    Statement stmt{
        db_,
        "SELECT COUNT(*) FROM studied_words "
        "JOIN words ON words.id = studied_words.word_id "
        "WHERE studied_words.user_id = ? "
        "AND CASE words.level "
        "WHEN 'A1' THEN 1 "
        "WHEN 'A2' THEN 2 "
        "WHEN 'B1' THEN 3 "
        "WHEN 'B2' THEN 4 "
        "WHEN 'C1' THEN 5 "
        "WHEN 'C2' THEN 6 "
        "END <= ?"
    };

    sqlite3_stmt* query{ stmt.get() };
    if (
        sqlite3_bind_int64(query, 1, userId) != SQLITE_OK ||
        sqlite3_bind_int(query, 2, levelRank(level)) != SQLITE_OK
    )
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }

    if (sqlite3_step(query) != SQLITE_ROW)
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }

    return sqlite3_column_int64(query, 0);
}


int64_t WordRepository::getAvailableWordCount(Level level) const
{
    Statement stmt{
        db_,
        R"(SELECT COUNT(*) FROM words
            WHERE CASE level
            WHEN 'A1' THEN 1
            WHEN 'A2' THEN 2
            WHEN 'B1' THEN 3
            WHEN 'B2' THEN 4
            WHEN 'C1' THEN 5
            WHEN 'C2' THEN 6
            END <= ?)"
    };

    sqlite3_stmt* query{ stmt.get() };
    if (sqlite3_bind_int(query, 1, levelRank(level)) != SQLITE_OK)
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }

    if (sqlite3_step(query) != SQLITE_ROW)
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }

    return sqlite3_column_int64(query, 0);
}


WordStatistics WordRepository::getStatistics(
    int64_t userId,
    Level level
) const
{
    Statement userTotalStmt{
        db_,
        "SELECT COUNT(*) FROM user_words "
        "WHERE user_id = ? AND CASE level "
        "WHEN 'A1' THEN 1 WHEN 'A2' THEN 2 WHEN 'B1' THEN 3 "
        "WHEN 'B2' THEN 4 WHEN 'C1' THEN 5 WHEN 'C2' THEN 6 END <= ?"
    };
    sqlite3_stmt* userTotalQuery{ userTotalStmt.get() };
    if (
        sqlite3_bind_int64(userTotalQuery, 1, userId) != SQLITE_OK ||
        sqlite3_bind_int(userTotalQuery, 2, levelRank(level)) != SQLITE_OK
    )
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }
    if (sqlite3_step(userTotalQuery) != SQLITE_ROW)
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }
    const int64_t total{
        getAvailableWordCount(level) +
        sqlite3_column_int64(userTotalQuery, 0)
    };

    Statement userStudiedStmt{
        db_,
        "SELECT COUNT(*) FROM studied_user_words "
        "JOIN user_words ON user_words.id = studied_user_words.user_word_id "
        "WHERE studied_user_words.user_id = ? AND CASE user_words.level "
        "WHEN 'A1' THEN 1 WHEN 'A2' THEN 2 WHEN 'B1' THEN 3 "
        "WHEN 'B2' THEN 4 WHEN 'C1' THEN 5 WHEN 'C2' THEN 6 END <= ?"
    };
    sqlite3_stmt* userStudiedQuery{ userStudiedStmt.get() };
    if (
        sqlite3_bind_int64(userStudiedQuery, 1, userId) != SQLITE_OK ||
        sqlite3_bind_int(userStudiedQuery, 2, levelRank(level)) != SQLITE_OK
    )
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }
    if (sqlite3_step(userStudiedQuery) != SQLITE_ROW)
    {
        throw std::runtime_error{ sqlite3_errmsg(db_) };
    }
    const int64_t studied{
        getStudiedWordCount(userId, level) +
        sqlite3_column_int64(userStudiedQuery, 0)
    };

    return {
        .studied = studied,
        .unstudied = total - studied,
        .total = total
    };
}


bool WordRepository::addUserWord(int64_t userId, const Word& word) const
{
    Statement insertWord{
        db_,
        "INSERT INTO user_words (user_id, word, transcription, level) "
        "VALUES (?, ?, ?, ?) "
        "ON CONFLICT (user_id, word) DO NOTHING"
    };

    sqlite3_stmt* query{ insertWord.get() };
    const std::string level{ levelToString(word.level) };
    if (
        sqlite3_bind_int64(query, 1, userId) != SQLITE_OK ||
        sqlite3_bind_text(
            query,
            2,
            word.word.c_str(),
            -1,
            SQLITE_TRANSIENT
        ) != SQLITE_OK ||
        sqlite3_bind_text(
            query,
            3,
            word.transcription.c_str(),
            -1,
            SQLITE_TRANSIENT
        ) != SQLITE_OK ||
        sqlite3_bind_text(
            query,
            4,
            level.c_str(),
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
    if (sqlite3_changes(db_) == 0)
    {
        return false;
    }

    const int64_t wordId{ sqlite3_last_insert_rowid(db_) };
    Statement insertTranslation{
        db_,
        "INSERT INTO user_word_translations (user_word_id, translation) "
        "VALUES (?, ?)"
    };
    sqlite3_stmt* translationQuery{ insertTranslation.get() };

    for (const auto& translation : word.translations)
    {
        if (
            sqlite3_bind_int64(translationQuery, 1, wordId) != SQLITE_OK ||
            sqlite3_bind_text(
                translationQuery,
                2,
                translation.c_str(),
                -1,
                SQLITE_TRANSIENT
            ) != SQLITE_OK
        )
        {
            throw std::runtime_error{ sqlite3_errmsg(db_) };
        }

        if (sqlite3_step(translationQuery) != SQLITE_DONE)
        {
            throw std::runtime_error{ sqlite3_errmsg(db_) };
        }
        if (sqlite3_reset(translationQuery) != SQLITE_OK)
        {
            throw std::runtime_error{ sqlite3_errmsg(db_) };
        }
        if (sqlite3_clear_bindings(translationQuery) != SQLITE_OK)
        {
            throw std::runtime_error{ sqlite3_errmsg(db_) };
        }
    }

    return true;
}
