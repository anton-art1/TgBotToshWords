#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <sqlite3.h>


struct IrregularVerb
{
    int64_t id;
    std::string baseForm;
    std::string pastSimple;
    std::string pastParticiple;
    std::string translation;
};


class IrregularVerbRepository
{
public:
    explicit IrregularVerbRepository(sqlite3* db);

    std::vector<IrregularVerb> listAll() const;
    bool hasSeen(int64_t userId, int64_t verbId) const;
    bool markSeen(int64_t userId, int64_t verbId) const;

private:
    sqlite3* db_;
};
