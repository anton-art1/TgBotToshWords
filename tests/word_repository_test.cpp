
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

    words.markWordAsStudied(42, Word{ .word = "hello" });

    BOOST_CHECK(words.getRandomUnstudiedWord(42, Level::A1) == std::nullopt);
    const auto studied{ words.getRandomStudiedWord(42, Level::A1) };
    const auto secondUnstudied{ words.getRandomUnstudiedWord(43, Level::A1) };
    BOOST_REQUIRE(studied);
    BOOST_REQUIRE(secondUnstudied);
    BOOST_CHECK(studied->word == "hello");
    BOOST_CHECK(secondUnstudied->word == "hello");

    words.markWordAsStudied(42, Word{ .word = "hello" });
    const auto studiedAgain{ words.getRandomStudiedWord(42, Level::A1) };
    BOOST_REQUIRE(studiedAgain);
    BOOST_CHECK(studiedAgain->word == "hello");
}

BOOST_AUTO_TEST_CASE(level_change_marks_lower_level_words_as_studied)
{
    Database database{ ":memory:" };
    UserRepository users{ database.handle() };
    users.saveLevel(42, Level::A1);
    insertWord(database.handle(), "builtin_a1", "A1");
    insertWord(database.handle(), "builtin_a2", "A2");
    insertWord(database.handle(), "builtin_b1", "B1");
    insertWord(database.handle(), "builtin_c1", "C1");

    const WordRepository words{ database.handle() };
    BOOST_REQUIRE(words.addUserWord(
        42,
        Word{
            .word = "custom_a1",
            .translations = { "перевод" },
            .level = Level::A1
        }
    ));
    BOOST_REQUIRE(words.addUserWord(
        42,
        Word{
            .word = "custom_a2",
            .translations = { "перевод" },
            .level = Level::A2
        }
    ));
    BOOST_REQUIRE(words.addUserWord(
        42,
        Word{
            .word = "custom_b1",
            .translations = { "перевод" },
            .level = Level::B1
        }
    ));

    words.markWordsBelowLevelAsStudied(42, Level::B1);

    BOOST_CHECK(!words.getRandomUnstudiedWord(42, Level::A1));
    BOOST_CHECK(!words.getRandomUnstudiedWord(42, Level::A2));
    BOOST_REQUIRE(words.getRandomUnstudiedWord(42, Level::B1));
    BOOST_REQUIRE(words.getRandomUnstudiedWord(42, Level::C1));
}

BOOST_AUTO_TEST_CASE(recently_shown_studied_words_are_skipped_when_possible)
{
    Database database{ ":memory:" };
    UserRepository users{ database.handle() };
    users.saveLevel(42, Level::A1);
    insertWord(database.handle(), "alpha", "A1");
    insertWord(database.handle(), "beta", "A1");

    const WordRepository words{ database.handle() };
    words.markWordAsStudied(42, Word{ .word = "alpha" });
    words.markWordAsStudied(42, Word{ .word = "beta" });

    const auto first{ words.getRandomStudiedWord(42, Level::A1) };
    BOOST_REQUIRE(first);
    const auto second{ words.getRandomStudiedWord(42, Level::A1) };
    BOOST_REQUIRE(second);
    BOOST_CHECK(first->word != second->word);

    const auto fallback{ words.getRandomStudiedWord(42, Level::A1) };
    BOOST_REQUIRE(fallback);
    BOOST_CHECK(fallback->word == first->word || fallback->word == second->word);
}

BOOST_AUTO_TEST_CASE(recently_shown_words_filter_resets_after_utc_day_changes)
{
    Database database{ ":memory:" };
    UserRepository users{ database.handle() };
    users.saveLevel(42, Level::A1);
    BOOST_REQUIRE(
        sqlite3_exec(
            database.handle(),
            "INSERT INTO recently_shown_words (user_id, text, filter_date) "
            "VALUES (42, '11111111', date('now', '-1 day'))",
            nullptr,
            nullptr,
            nullptr
        ) == SQLITE_OK
    );

    const WordRepository words{ database.handle() };
    BOOST_CHECK(words.getRandomStudiedWord(42, Level::A1) == std::nullopt);

    sqlite3_stmt* query{};
    BOOST_REQUIRE(
        sqlite3_prepare_v2(
            database.handle(),
            "SELECT text, filter_date = date('now') "
            "FROM recently_shown_words WHERE user_id = 42",
            -1,
            &query,
            nullptr
        ) == SQLITE_OK
    );
    BOOST_REQUIRE(sqlite3_step(query) == SQLITE_ROW);
    BOOST_CHECK(
        std::string{
            reinterpret_cast<const char*>(sqlite3_column_text(query, 0))
        } == "00000000"
    );
    BOOST_CHECK(sqlite3_column_int(query, 1) == 1);
    BOOST_REQUIRE(sqlite3_finalize(query) == SQLITE_OK);
}

BOOST_AUTO_TEST_CASE(random_user_word_only_uses_the_requested_level)
{
    Database database{ ":memory:" };
    UserRepository users{ database.handle() };
    users.saveLevel(42, Level::A2);
    const WordRepository words{ database.handle() };
    insertWord(database.handle(), "lower_builtin", "A1");
    BOOST_REQUIRE(words.addUserWord(
        42,
        Word{
            .word = "lower_custom",
            .translations = { "перевод" },
            .level = Level::A1
        }
    ));

    BOOST_CHECK(
        words.getRandomUnstudiedWord(42, Level::A2) == std::nullopt
    );

    words.markWordAsStudied(
        42,
        Word{ .word = "lower_builtin", .level = Level::A1 }
    );
    words.markWordAsStudied(
        42,
        Word{
            .word = "lower_custom",
            .level = Level::A1,
            .isUserWord = true
        }
    );
    BOOST_CHECK(
        words.getRandomStudiedWord(42, Level::A2) == std::nullopt
    );

    insertWord(database.handle(), "requested_builtin", "A2");
    BOOST_REQUIRE(words.addUserWord(
        42,
        Word{
            .word = "requested_custom",
            .translations = { "перевод" },
            .level = Level::A2
        }
    ));
    const auto unstudied{
        words.getRandomUnstudiedWord(42, Level::A2)
    };
    BOOST_REQUIRE(unstudied);
    BOOST_CHECK(unstudied->level == Level::A2);

    words.markWordAsStudied(
        42,
        Word{ .word = "requested_builtin", .level = Level::A2 }
    );
    words.markWordAsStudied(
        42,
        Word{
            .word = "requested_custom",
            .level = Level::A2,
            .isUserWord = true
        }
    );
    const auto studied{ words.getRandomStudiedWord(42, Level::A2) };
    BOOST_REQUIRE(studied);
    BOOST_CHECK(studied->level == Level::A2);
}

BOOST_AUTO_TEST_CASE(statistics_count_only_words_available_at_user_level)
{
    Database database{ ":memory:" };
    UserRepository users{ database.handle() };
    users.saveLevel(42, Level::A2);
    insertWord(database.handle(), "hello", "A1");
    insertWord(database.handle(), "world", "A2");
    insertWord(database.handle(), "advanced", "B1");

    const WordRepository words{ database.handle() };
    words.markWordAsStudied(42, Word{ .word = "hello" });

    const auto statistics{ words.getStatistics(42, Level::A2) };
    BOOST_CHECK(statistics.studied == 1);
    BOOST_CHECK(statistics.unstudied == 1);
    BOOST_CHECK(statistics.total == 2);
    BOOST_CHECK(words.getAvailableWordCount(Level::A1) == 1);
    BOOST_CHECK(words.getStudiedWordCount(42, Level::A2) == 1);
}

BOOST_AUTO_TEST_CASE(user_can_add_a_word_with_multiple_translations)
{
    Database database{ ":memory:" };
    UserRepository users{ database.handle() };
    users.saveLevel(42, Level::B1);

    const WordRepository words{ database.handle() };
    const Word word{
        .word = "bright",
        .transcription = "/braɪt/",
        .translations = { "яркий", "умный" },
        .level = Level::B1
    };

    BOOST_CHECK(words.addUserWord(42, word));
    BOOST_CHECK(!words.addUserWord(42, word));

    const auto unstudied{ words.getRandomUnstudiedWord(42, Level::B1) };
    BOOST_REQUIRE(unstudied);
    BOOST_CHECK(unstudied->isUserWord);
    BOOST_CHECK(unstudied->word == "bright");
    BOOST_CHECK(unstudied->translations.size() == 2);

    words.markWordAsStudied(42, *unstudied);
    const auto studied{ words.getRandomStudiedWord(42, Level::B1) };
    BOOST_REQUIRE(studied);
    BOOST_CHECK(studied->isUserWord);
    BOOST_CHECK(studied->word == "bright");

    const auto statistics{ words.getStatistics(42, Level::B1) };
    BOOST_CHECK(statistics.studied == 1);
    BOOST_CHECK(statistics.unstudied == 0);
    BOOST_CHECK(statistics.total == 1);

    sqlite3_stmt* query{};
    BOOST_REQUIRE(
        sqlite3_prepare_v2(
            database.handle(),
            "SELECT user_words.word, user_words.transcription, user_words.level, "
            "COUNT(user_word_translations.translation) "
            "FROM user_words "
            "JOIN user_word_translations "
            "ON user_word_translations.user_word_id = user_words.id "
            "WHERE user_words.user_id = ? AND user_words.word = ?",
            -1,
            &query,
            nullptr
        ) == SQLITE_OK
    );
    BOOST_REQUIRE(sqlite3_bind_int64(query, 1, 42) == SQLITE_OK);
    BOOST_REQUIRE(
        sqlite3_bind_text(query, 2, "bright", -1, SQLITE_TRANSIENT) == SQLITE_OK
    );
    BOOST_REQUIRE(sqlite3_step(query) == SQLITE_ROW);
    BOOST_CHECK(
        std::string{
            reinterpret_cast<const char*>(sqlite3_column_text(query, 0))
        } == "bright"
    );
    BOOST_CHECK(
        std::string{
            reinterpret_cast<const char*>(sqlite3_column_text(query, 1))
        } == "/braɪt/"
    );
    BOOST_CHECK(
        std::string{
            reinterpret_cast<const char*>(sqlite3_column_text(query, 2))
        } == "B1"
    );
    BOOST_CHECK(sqlite3_column_int(query, 3) == 2);
    BOOST_REQUIRE(sqlite3_finalize(query) == SQLITE_OK);
}
