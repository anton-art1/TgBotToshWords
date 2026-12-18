
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <sqlite3.h>


struct SupportTicket
{
    int64_t id;
    int64_t userId;
    std::string message;
    std::string createdAt;
    bool answered;
};


class SupportTicketRepository
{
public:
    explicit SupportTicketRepository(sqlite3* db);

    int64_t create(int64_t userId, const std::string& message) const;
    std::optional<SupportTicket> findById(int64_t ticketId) const;
    void markAnswered(int64_t ticketId) const;
    std::vector<SupportTicket> listForUser(int64_t userId) const;
    std::vector<SupportTicket> listAll() const;

private:
    sqlite3* db_;
};
