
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
    bool isUserWord{};
};

struct WordStatistics
{
    int64_t studied;
    int64_t unstudied;
    int64_t total;
};


class WordRepository
{
public:
    WordRepository(sqlite3* db);

    std::optional<Word> getRandomWord(Level level) const;
    std::optional<Word> getRandomUnstudiedWord(
        int64_t userId,
        Level level
    ) const;
    std::optional<Word> getRandomStudiedWord(
        int64_t userId,
        Level level
    ) const;
    void markWordAsStudied(int64_t userId, const Word& word) const;
    void markWordsBelowLevelAsStudied(int64_t userId, Level level) const;
    int64_t getStudiedWordCount(int64_t userId, Level level) const;
    int64_t getAvailableWordCount(Level level) const;
    WordStatistics getStatistics(int64_t userId, Level level) const;
    bool addUserWord(int64_t userId, const Word& word) const;

private:
    sqlite3* db_;
};
