
#pragma once

#include <optional>
#include <cstdint>
#include <string>
#include <vector>

#include <sqlite3.h>

#include "../misc/level.h"
#include "../misc/userState.h"


struct Word
{
    std::string word;
    std::string transcription;
    std::vector<std::string> translations;
    Level level;
};


class WordRepository
{
public:
    WordRepository(sqlite3* db);

    std::optional<std::string> getRandomWord(Level level) const;
    std::optional<std::string> getRandomUnstudiedWord(
        int64_t userId,
        Level level
    ) const;
    std::optional<std::string> getRandomStudiedWord(
        int64_t userId,
        Level level
    ) const;
    void markWordAsStudied(int64_t userId, const std::string& word) const;

private:
    sqlite3* db_;
};
