#define BOOST_TEST_MODULE WordRepositoryTests
#include <boost/test/included/unit_test.hpp>

#include "database/database.h"
#include "repositories/userRepository.h"
#include "repositories/wordRepository.h"


namespace
{
    void insertWord(sqlite3* db, const char* word, const char* level)
    {
        sqlite3_stmt* query{};
        const char* sql{
            "INSERT INTO words (word, transcription, level) VALUES (?, '', ?)"
        };

        BOOST_REQUIRE(
            sqlite3_prepare_v2(db, sql, -1, &query, nullptr) == SQLITE_OK
        );

        BOOST_REQUIRE(sqlite3_bind_text(query, 1, word, -1, SQLITE_TRANSIENT) == SQLITE_OK);
        BOOST_REQUIRE(sqlite3_bind_text(query, 2, level, -1, SQLITE_TRANSIENT) == SQLITE_OK);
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
    BOOST_CHECK(*word == "basic" || *word == "elementary");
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
    BOOST_CHECK(words.getRandomUnstudiedWord(42, Level::A1) == "hello");

    words.markWordAsStudied(42, "hello");

    BOOST_CHECK(words.getRandomUnstudiedWord(42, Level::A1) == std::nullopt);
    BOOST_CHECK(words.getRandomStudiedWord(42, Level::A1) == "hello");
    BOOST_CHECK(words.getRandomUnstudiedWord(43, Level::A1) == "hello");

    words.markWordAsStudied(42, "hello");
    BOOST_CHECK(words.getRandomStudiedWord(42, Level::A1) == "hello");
}
