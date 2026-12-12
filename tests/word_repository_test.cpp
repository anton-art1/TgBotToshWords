#define BOOST_TEST_MODULE WordRepositoryTests
#include <boost/test/included/unit_test.hpp>

#include "database/database.h"
#include "repositories/userRepository.h"
#include "repositories/wordRepository.h"


namespace
{
    void insertWord(
        sqlite3* db,
        const char* word,
        const char* level,
        const char* transcription = ""
    )
    {
        sqlite3_stmt* query{};
        const char* sql{
            "INSERT INTO words (word, transcription, level) VALUES (?, ?, ?)"
        };

        BOOST_REQUIRE(
            sqlite3_prepare_v2(db, sql, -1, &query, nullptr) == SQLITE_OK
        );

        BOOST_REQUIRE(sqlite3_bind_text(query, 1, word, -1, SQLITE_TRANSIENT) == SQLITE_OK);
        BOOST_REQUIRE(
            sqlite3_bind_text(
                query,
                2,
                transcription,
                -1,
                SQLITE_TRANSIENT
            ) == SQLITE_OK
        );
        BOOST_REQUIRE(
            sqlite3_bind_text(query, 3, level, -1, SQLITE_TRANSIENT) == SQLITE_OK
        );
        BOOST_REQUIRE(sqlite3_step(query) == SQLITE_DONE);
        BOOST_REQUIRE(sqlite3_finalize(query) == SQLITE_OK);
    }

    void insertTranslation(sqlite3* db, const char* word, const char* translation)
    {
        sqlite3_stmt* query{};
        const char* sql{
            "INSERT INTO word_translations (word_id, translation) "
            "SELECT id, ? FROM words WHERE word = ?"
        };

        BOOST_REQUIRE(
            sqlite3_prepare_v2(db, sql, -1, &query, nullptr) == SQLITE_OK
        );
        BOOST_REQUIRE(
            sqlite3_bind_text(query, 1, translation, -1, SQLITE_TRANSIENT) ==
                SQLITE_OK
        );
        BOOST_REQUIRE(
            sqlite3_bind_text(query, 2, word, -1, SQLITE_TRANSIENT) == SQLITE_OK
        );
        BOOST_REQUIRE(sqlite3_step(query) == SQLITE_DONE);
        BOOST_REQUIRE(sqlite3_finalize(query) == SQLITE_OK);
    }
}


BOOST_AUTO_TEST_CASE(random_word_returns_empty_when_no_level_matches)
{
    Database database{ ":memory:" };
    insertWord(database.handle(), "above", "B1");

    const WordRepository repository{ database.handle() };
    BOOST_CHECK(!repository.getRandomWord(Level::A1));
}


BOOST_AUTO_TEST_CASE(random_word_only_returns_level_or_below)
{
    Database database{ ":memory:" };
    insertWord(database.handle(), "basic", "A1");
    insertWord(database.handle(), "elementary", "A2");
    insertWord(database.handle(), "intermediate", "B1");

    const WordRepository repository{ database.handle() };
    const auto word{ repository.getRandomWord(Level::A2) };

    BOOST_REQUIRE(word);
    BOOST_CHECK(word->word == "basic" || word->word == "elementary");
}

BOOST_AUTO_TEST_CASE(random_word_returns_all_word_fields)
{
    Database database{ ":memory:" };
    insertWord(database.handle(), "apple", "A1", "/ˈæp.əl/");
    insertTranslation(database.handle(), "apple", "яблоко; плод яблони");

    const WordRepository repository{ database.handle() };
    const auto word{ repository.getRandomWord(Level::A1) };

    BOOST_REQUIRE(word);
    BOOST_CHECK(word->word == "apple");
    BOOST_CHECK(word->transcription == "/ˈæp.əl/");
    BOOST_CHECK(word->level == Level::A1);
    BOOST_CHECK(word->translations.size() == 2);
    BOOST_CHECK(
        word->translations[0] == "плод яблони" &&
        word->translations[1] == "яблоко"
    );
}


BOOST_AUTO_TEST_CASE(studied_words_are_tracked_per_user)
{
    Database database{ ":memory:" };
    UserRepository users{ database.handle() };
    users.saveLevel(42, Level::A1);
    users.saveLevel(43, Level::A1);
    insertWord(database.handle(), "hello", "A1");

    const WordRepository words{ database.handle() };

    BOOST_CHECK(words.getRandomStudiedWord(42, Level::A1) == std::nullopt);
    const auto firstUnstudied{
        words.getRandomUnstudiedWord(42, Level::A1)
    };
    BOOST_REQUIRE(firstUnstudied);
    BOOST_CHECK(firstUnstudied->word == "hello");

    words.markWordAsStudied(42, "hello");

    BOOST_CHECK(words.getRandomUnstudiedWord(42, Level::A1) == std::nullopt);
    const auto studied{ words.getRandomStudiedWord(42, Level::A1) };
    const auto secondUnstudied{ words.getRandomUnstudiedWord(43, Level::A1) };
    BOOST_REQUIRE(studied);
    BOOST_REQUIRE(secondUnstudied);
    BOOST_CHECK(studied->word == "hello");
    BOOST_CHECK(secondUnstudied->word == "hello");

    words.markWordAsStudied(42, "hello");
    const auto studiedAgain{ words.getRandomStudiedWord(42, Level::A1) };
    BOOST_REQUIRE(studiedAgain);
    BOOST_CHECK(studiedAgain->word == "hello");
}
