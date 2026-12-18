
#include <flat_map>

#include "level.h"


std::expected<Level, std::string> parseLevel(const std::string& data)
{
    static std::flat_map<std::string, Level> validLevels{
        { "level_A1", Level::A1 },
        { "level_A2", Level::A2 },
        { "level_B1", Level::B1 },
        { "level_B2", Level::B2 },
        { "level_C1", Level::C1 },
        { "level_C2", Level::C2 }
    };

    auto valueIt{ validLevels.find(data) };
    if (valueIt == validLevels.end())
    {
        return std::unexpected{ "Неизвестный уровень английского." };
    }
    return valueIt->second;
}


std::string levelToString(Level level)
{
    static std::flat_map<Level, std::string> levels{
        { Level::A1, "A1" },
        { Level::A2, "A2" },
        { Level::B1, "B1" },
        { Level::B2, "B2" },
        { Level::C1, "C1" },
        { Level::C2, "C2" }
    };

    return levels[level];
}
