#define BOOST_TEST_MODULE SupportTicketRepositoryTests
#include <boost/test/included/unit_test.hpp>

#include "database/database.h"
#include "repositories/supportTicketRepository.h"


BOOST_AUTO_TEST_CASE(tickets_are_listed_per_user_and_globally)
{
    Database database{ ":memory:" };
    const SupportTicketRepository tickets{ database.handle() };

    const int64_t firstTicket{ tickets.create(42, "First request") };
    const int64_t secondTicket{ tickets.create(42, "Second request") };
    const int64_t otherUsersTicket{ tickets.create(43, "Another request") };

    const auto userTickets{ tickets.listForUser(42) };
    BOOST_REQUIRE(userTickets.size() == 2);
    BOOST_CHECK(userTickets[0].id == secondTicket);
    BOOST_CHECK(userTickets[0].userId == 42);
    BOOST_CHECK(userTickets[0].message == "Second request");
    BOOST_CHECK(userTickets[1].id == firstTicket);

    const auto allTickets{ tickets.listAll() };
    BOOST_REQUIRE(allTickets.size() == 3);
    BOOST_CHECK(allTickets[0].id == otherUsersTicket);
    BOOST_CHECK(allTickets[0].userId == 43);
    BOOST_CHECK(!allTickets[0].createdAt.empty());

    const auto ticket{ tickets.findById(firstTicket) };
    BOOST_REQUIRE(ticket.has_value());
    BOOST_CHECK(ticket->userId == 42);
    BOOST_CHECK(ticket->message == "First request");
    BOOST_CHECK(!ticket->answered);
    BOOST_CHECK(!tickets.findById(999).has_value());

    tickets.markAnswered(firstTicket);

    const auto answeredTicket{ tickets.findById(firstTicket) };
    BOOST_REQUIRE(answeredTicket.has_value());
    BOOST_CHECK(answeredTicket->answered);
    BOOST_CHECK(tickets.listAll().size() == 2);
    BOOST_CHECK(tickets.listForUser(42).size() == 2);
}
