#define BOOST_TEST_MODULE IrregularVerbRepositoryTests
#include <boost/test/included/unit_test.hpp>

#include "database/database.h"
#include "repositories/irregularVerbRepository.h"


BOOST_AUTO_TEST_CASE(verbs_are_seeded_and_first_seen_is_tracked_per_user)
{
    Database database{ ":memory:" };
    BOOST_REQUIRE(
        sqlite3_exec(
            database.handle(),
            "INSERT INTO users (telegram_id, level) "
            "VALUES (42, 'A1'), (43, 'A1')",
            nullptr,
            nullptr,
            nullptr
        ) == SQLITE_OK
    );

    const IrregularVerbRepository verbs{ database.handle() };
    const auto allVerbs{ verbs.listAll() };
    BOOST_REQUIRE(allVerbs.size() == 49);
    BOOST_CHECK(allVerbs.front().baseForm == "be");
    BOOST_CHECK(allVerbs.front().pastSimple == "was/were");
    BOOST_CHECK(allVerbs.front().pastParticiple == "been");

    const int64_t firstVerbId{ allVerbs.front().id };
    BOOST_CHECK(!verbs.hasSeen(42, firstVerbId));
    BOOST_CHECK(!verbs.hasSeen(43, firstVerbId));
    BOOST_CHECK(verbs.markSeen(42, firstVerbId));
    BOOST_CHECK(!verbs.markSeen(42, firstVerbId));
    BOOST_CHECK(verbs.markSeen(43, firstVerbId));
    BOOST_CHECK(verbs.hasSeen(42, firstVerbId));
    BOOST_CHECK(verbs.hasSeen(43, firstVerbId));
}
