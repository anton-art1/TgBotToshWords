
#pragma once


#include <optional>
#include <cstdint>

#include <sqlite3.h>


#include "../misc/level.h"
#include "../misc/userState.h"


class UserRepository
{
public:
    UserRepository(sqlite3* db);

    void saveLevel(int64_t userId, Level level);
    std::optional<Level> findLevel(int64_t userId) const;
    void saveState(int64_t userId, UserState state);
    std::optional<UserState> findState(int64_t userId) const;

private:
    sqlite3* db_;
};
