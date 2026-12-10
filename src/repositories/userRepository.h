
#pragma once


#include <optional>
#include <cstdint>

#include <sqlite3.h>

#include "../misc/level.h"


class UserRepository
{
public:
    UserRepository(sqlite3* db);

    void saveLevel(int64_t userId, Level level);
    std::optional<Level> findLevel(int64_t userId) const;

private:
    sqlite3* db_;
};
