
#pragma once

#include <expected>
#include <string>


enum class Level
{
    A1,
    A2,
    B1,
    B2,
    C1,
    C2


};


std::expected<Level, std::string> parseLevel(const std::string& data);


std::string levelToString(Level level);
