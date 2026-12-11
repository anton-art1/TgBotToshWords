#define BOOST_TEST_MODULE UserRepositoryTests
#include <boost/test/included/unit_test.hpp>

#include "database/database.h"
#include "repositories/userRepository.h"

BOOST_AUTO_TEST_CASE(find_level_returns_empty_for_unknown_user)
{
    Database database{ ":memory:" };
    const UserRepository repository{ database.handle() };

    BOOST_CHECK(!repository.findLevel(42));
}

BOOST_AUTO_TEST_CASE(state_round_trips_through_repository)
{
    Database database{ ":memory:" };

    {
        UserRepository repository{ database.handle() };
        repository.saveState(42, UserState::ChoosingLevel);
    }

    const UserRepository repository{ database.handle() };
    const auto state{ repository.findState(42) };
    BOOST_REQUIRE(state);
    BOOST_CHECK(
        static_cast<int>(*state) ==
        static_cast<int>(UserState::ChoosingLevel)
    );
}

BOOST_AUTO_TEST_CASE(find_state_returns_empty_for_unknown_user)
{
    Database database{ ":memory:" };
    const UserRepository repository{ database.handle() };

    BOOST_CHECK(!repository.findState(42));
}
