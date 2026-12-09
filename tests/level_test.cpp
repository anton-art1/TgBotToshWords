
#define BOOST_TEST_MODULE LevelTests
#include <boost/test/included/unit_test.hpp>

#include "misc/level.h"

BOOST_AUTO_TEST_CASE(parse_level_callback_data)
{
    const auto parsedLevel{ parseLevel("level_B1") };
    BOOST_REQUIRE(parsedLevel);
    BOOST_TEST(levelToString(parsedLevel.value()) == "B1");

    const auto invalidLevel{ parseLevel("level_invalid") };
    BOOST_TEST(!invalidLevel);
}
